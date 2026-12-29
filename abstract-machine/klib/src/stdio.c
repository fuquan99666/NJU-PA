#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <limits.h>
#include <stdarg.h>
#include <stdint.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

typedef struct {
  void (*put)(void *ctx, char c);
  void *ctx;
  size_t limit;
  size_t count;
} Sink;

typedef struct {
  bool left;
  bool zero;
  bool plus;
  bool space;
  bool alt;
  int width;
  int prec;
  enum {
    LEN_NONE,
    LEN_HH,
    LEN_H,
    LEN_L,
    LEN_LL,
  } len;
  char conv;
} Spec;

typedef struct {
  char *buf;
  size_t pos;
} BufCtx;

static void emit(Sink *sink, char c) {
  if (sink->count < sink->limit) {
    sink->put(sink->ctx, c);
  }
  sink->count++;
}

static void emit_repeat(Sink *sink, char c, int count) {
  for (int i = 0; i < count; i++) {
    emit(sink, c);
  }
}

static int parse_decimal(const char **pp) {
  int value = 0;
  while (**pp >= '0' && **pp <= '9') {
    int digit = **pp - '0';
    if (value <= (INT_MAX - digit) / 10) {
      value = value * 10 + digit;
    }
    (*pp)++;
  }
  return value;
}

static const char *parse_spec(const char *p, Spec *spec) {
  *spec = (Spec){ .prec = -1 };

  for (;; p++) {
    if (*p == '-') {
      spec->left = true;
    } else if (*p == '0') {
      spec->zero = true;
    } else if (*p == '+') {
      spec->plus = true;
    } else if (*p == ' ') {
      spec->space = true;
    } else if (*p == '#') {
      spec->alt = true;
    } else {
      break;
    }
  }

  spec->width = parse_decimal(&p);

  if (*p == '.') {
    p++;
    spec->prec = parse_decimal(&p);
  }

  if (p[0] == 'h' && p[1] == 'h') {
    spec->len = LEN_HH;
    p += 2;
  } else if (*p == 'h') {
    spec->len = LEN_H;
    p++;
  } else if (p[0] == 'l' && p[1] == 'l') {
    spec->len = LEN_LL;
    p += 2;
  } else if (*p == 'l') {
    spec->len = LEN_L;
    p++;
  }

  spec->conv = *p;
  return (*p == '\0') ? p : p + 1;
}

static void emit_padded(Sink *sink, const Spec *spec, const char *data, int len) {
  int padding = spec->width > len ? spec->width - len : 0;
  if (!spec->left) {
    emit_repeat(sink, ' ', padding);
  }
  for (int i = 0; i < len; i++) {
    emit(sink, data[i]);
  }
  if (spec->left) {
    emit_repeat(sink, ' ', padding);
  }
}

static void emit_integer(Sink *sink, const Spec *spec, uint64_t magnitude,
                         char sign, int base) {
  static const char lower_digits[] = "0123456789abcdef";
  static const char upper_digits[] = "0123456789ABCDEF";
  const char *digit_chars = (spec->conv == 'X') ? upper_digits : lower_digits;

  char reversed[24];
  int ndigits = 0;
  uint64_t value = magnitude;
  do {
    reversed[ndigits++] = digit_chars[value % base];
    value /= base;
  } while (value != 0);

  int precision_zeros = 0;
  if (spec->prec == 0 && magnitude == 0) {
    ndigits = 0;
  } else if (spec->prec > ndigits) {
    precision_zeros = spec->prec - ndigits;
  }

  char prefix[4];
  int prefix_len = 0;
  if (sign != '\0') {
    prefix[prefix_len++] = sign;
  }
  if (base == 16 && (spec->conv == 'p' || (spec->alt && magnitude != 0))) {
    prefix[prefix_len++] = '0';
    prefix[prefix_len++] = (spec->conv == 'X') ? 'X' : 'x';
  } else if (base == 8 && spec->alt) {
    bool has_leading_zero = precision_zeros > 0 ||
                            (ndigits > 0 && reversed[ndigits - 1] == '0');
    if (!has_leading_zero) {
      prefix[prefix_len++] = '0';
    }
  }

  int core_len = prefix_len + precision_zeros + ndigits;
  int padding = spec->width > core_len ? spec->width - core_len : 0;
  bool zero_pad = spec->zero && !spec->left && spec->prec < 0;

  if (!spec->left && !zero_pad) {
    emit_repeat(sink, ' ', padding);
  }
  for (int i = 0; i < prefix_len; i++) {
    emit(sink, prefix[i]);
  }
  if (zero_pad) {
    emit_repeat(sink, '0', padding);
  }
  emit_repeat(sink, '0', precision_zeros);
  for (int i = ndigits - 1; i >= 0; i--) {
    emit(sink, reversed[i]);
  }
  if (spec->left) {
    emit_repeat(sink, ' ', padding);
  }
}

static int vformat(Sink *sink, const char *fmt, va_list ap) {
  while (*fmt != '\0') {
    if (*fmt != '%') {
      emit(sink, *fmt++);
      continue;
    }

    fmt++;
    Spec spec;
    fmt = parse_spec(fmt, &spec);
    if (spec.conv == '\0') {
      emit(sink, '%');
      break;
    }

    switch (spec.conv) {
      case '%':
        emit(sink, '%');
        break;

      case 'c': {
        char c = (char)va_arg(ap, int);
        emit_padded(sink, &spec, &c, 1);
        break;
      }

      case 's': {
        const char *s = va_arg(ap, const char *);
        if (s == NULL) {
          panic("printf: null string");
        }
        int len = (int)strlen(s);

        // if prec less than len, we need to truncate the string to prec length
        if (spec.prec >= 0 && spec.prec < len) {
          len = spec.prec;
        }
        emit_padded(sink, &spec, s, len);
        break;
      }

      case 'd':
      case 'i': {
        int64_t value;
        switch (spec.len) {
          case LEN_HH: value = (signed char)va_arg(ap, int); break;
          case LEN_H:  value = (short)va_arg(ap, int); break;
          case LEN_L:  value = va_arg(ap, long); break;
          case LEN_LL: value = va_arg(ap, long long); break;
          default:     value = va_arg(ap, int); break;
        }
        char sign = '\0';
        uint64_t magnitude;
        if (value < 0) {
          sign = '-';
          magnitude = (uint64_t)(-(value + 1)) + 1;
        } else {
          magnitude = (uint64_t)value;
          if (spec.plus) {
            sign = '+';
          } else if (spec.space) {
            sign = ' ';
          }
        }
        emit_integer(sink, &spec, magnitude, sign, 10);
        break;
      }

      case 'u':
      case 'o':
      case 'x':
      case 'X':
      case 'p': {
        uint64_t value;
        if (spec.conv == 'p') {
          value = (uintptr_t)va_arg(ap, void *);
        } else {
          switch (spec.len) {
            case LEN_HH: value = (unsigned char)va_arg(ap, int); break;
            case LEN_H:  value = (unsigned short)va_arg(ap, int); break;
            case LEN_L:  value = va_arg(ap, unsigned long); break;
            case LEN_LL: value = va_arg(ap, unsigned long long); break;
            default:     value = va_arg(ap, unsigned int); break;
          }
        }
        int base = spec.conv == 'o' ? 8 : (spec.conv == 'u' ? 10 : 16);
        emit_integer(sink, &spec, value, '\0', base);
        break;
      }

      default:
        emit(sink, '%');
        emit(sink, spec.conv);
        break;
    }
  }
  return (int)sink->count;
}

static void put_buf(void *ctx, char c) {
  BufCtx *buf = ctx;
  buf->buf[buf->pos++] = c;
}

static void put_stdout(void *ctx, char c) {
  (void)ctx;
  putch(c);
}

int printf(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  Sink sink = { .put = put_stdout, .ctx = NULL, .limit = (size_t)-1, .count = 0 };
  int len = vformat(&sink, fmt, ap);
  va_end(ap);
  return len;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  BufCtx buf = { .buf = out, .pos = 0 };
  Sink sink = { .put = put_buf, .ctx = &buf, .limit = (size_t)-1, .count = 0 };
  int len = vformat(&sink, fmt, ap);
  out[buf.pos] = '\0';
  return len;
}

int sprintf(char *out, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int len = vsprintf(out, fmt, ap);
  va_end(ap);
  return len;
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  BufCtx buf = { .buf = out, .pos = 0 };
  Sink sink = {
    .put = put_buf,
    .ctx = &buf,
    .limit = n > 0 ? n - 1 : 0,
    .count = 0,
  };
  int len = vformat(&sink, fmt, ap);
  if (n > 0) {
    out[buf.pos] = '\0';
  }
  return len;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int len = vsnprintf(out, n, fmt, ap);
  va_end(ap);
  return len;
}

#endif
