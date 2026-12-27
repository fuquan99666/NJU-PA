#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

/*
仔细一想，printf, sprintf, snprintf, vsprintf, vsnprintf 这些函数的核心逻辑都是相同的，为了
避免重复代码，我们可以将这些函数的核心逻辑抽象出来，写成一个 vformat 函数，然后通过回调函数来实现不同的输出方式。
*/

// 三个基本函数申明
#define MAX_OUTPUT_LEN 1024

// 1. 核心格式化函数：把结果逐个字符交给 out 回调
static int vformat(void (*out)(char, void *), void *ctx, const char *fmt, va_list ap, int max_len);

// 2. sprintf 的回调：写进缓冲区
static void out_buf(char c, void *ctx);

// 3. printf 的回调：调用 putch，直接标准输出
static void out_putch(char c, void *ctx);

/**
 * @brief based on fmt, parse the variable arguments and output the result to the output buffer or stdout 
 * @param out pointer to the output function 
 * @param ctx pointer to the context for the output function
 * @param fmt format string
 * @param ap variable arguments list 
 * @param max_len maximum length of the output
 * @return the number of characters outputted 
 */
static int vformat(void (*out)(char, void *), void *ctx, const char *fmt, va_list ap, int max_len) {
  int total = 0;

  if (max_len <= 0) {
    return 0;
  }

  while (*fmt && total < max_len) {
    if (*fmt == '%') {
      fmt++;
      switch (*fmt++)
      {
      case 's': {
        char *s = va_arg(ap, char *);
        for (; *s; s++) {
          out(*s, ctx);
          ctx++;
          total++;
        }
        break;
      }
      case 'd': {
        int d = va_arg(ap, int);
        char buf[32];
        itoa(d, buf, 10, false);
        for (char *q = buf; *q; q++) {
          out(*q, ctx);
          ctx++;
          total++;
        }
        break;
      }
      case 'u': {
        unsigned int d = va_arg(ap, unsigned int);
        char buf[32];
        itoa(d, buf, 10, true);
        for (char *q = buf; *q; q++) {
          out(*q, ctx);
          ctx++;
          total++;
        }
        break;
      }
      case '0': {
        // handle %0xd, where x is the width
        int width = 0;
        while (*fmt >= '0' && *fmt <= '9') {
          width = width * 10 + (*fmt - '0');
          fmt++;
        } 

        // now just support %0xd for integer
        if (*fmt == 'd') {
          fmt++;
          int d = va_arg(ap, int);
          char buf[32];
          itoa(d, buf, 10, false);
          int len = strlen(buf);
          for (int i = 0; i < width - len; i++) {
            out('0', ctx);
            ctx++;
            total++;
          }
          for (char *q = buf; *q; q++) {
            out(*q, ctx);
            ctx++;
            total++;
          }
        }
        else if (*fmt == 'u') {
          fmt++;
          unsigned int d = va_arg(ap, unsigned int);
          char buf[32];
          itoa(d, buf, 10, true);
          int len = strlen(buf);
          for (int i = 0; i < width - len; i++) {
            out('0', ctx);
            ctx++;
            total++;
          }
          for (char *q = buf; *q; q++) {
            out(*q, ctx);
            ctx++;
            total++;
          }
        }
        else if (*fmt == 'x') {
          fmt++;
          unsigned int d = va_arg(ap, unsigned int);
          char buf[32];
          itoa(d, buf, 16, true);
          int len = strlen(buf);
          for (int i = 0; i < width - len; i++) {
            out('0', ctx);
            ctx++;
            total++;
          }
          for (char *q = buf; *q; q++) {
            out(*q, ctx);
            ctx++;
            total++;
          }
        } else {
          panic("Only support %0xd,u,x format for now");
        } 
        break;
      }
      default:
        panic("Not implemented");
        break;
      }
    } else {
      out(*fmt++, ctx);
      ctx++;
      total++;
    }
  }
  return total;
}

/**
 * @brief callback function for sprintf, write the character to the output buffer
 * @param c character to write 
 * @param ctx pointer to the output buffer
 * @return void 
 */
static void out_buf(char c, void *ctx) {
  *(char *)ctx = c;
}

/**
 * @brief callback function for printf, write the character to the stdout
 * @param c character to write
 * @param ctx pointer to the context, not used here
 * @return void
 */
static void out_putch(char c, void *ctx) {
  putch(c);
  (void)ctx; // suppress unused parameter warning
}

/**
 * @brief printf function write output to stdout according to the format string fmt
 * @param fmt format string 
 * @param ... variable arguments 
 * @return If successful, the total number of bytes printed (excluding the null byte used to end output to strings).
 * On error, a negative value is returned, and errno is set to indicate the error.
 */
int printf(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int total = vformat(out_putch, NULL, fmt, ap, MAX_OUTPUT_LEN);
  va_end(ap);
  return total;
}

/**
 * @brief vsprintf like sprintf, but takes a va_list instead of a variable number of arguments.
 * @param out pointer to the output buffer
 * @param fmt format string
 * @param ap variable arguments list
 * @return On success, the number of characters written to the buffer, excluding the null byte ('\0')
 * On error, a negative value is returned, and errno is set to indicate the error.
 */
int vsprintf(char *out, const char *fmt, va_list ap) {

  int total = vformat(out_buf, out, fmt, ap, MAX_OUTPUT_LEN);
  out[total] = '\0'; // null terminate the output buffer
  return total;
}

/**
 * @brief like snprintf, but no check for the buffer size. Compared with printf, it writes the output to the buffer instead of the stdout.
 * @param out pointer to the output buffer
 * @param fmt format string
 * @param ... variable arguments
 * @return the number of characters written to the buffer, excluding the null byte '\0'
 */
int sprintf(char *out, const char *fmt, ...) {

  va_list ap;
  va_start(ap, fmt);

  int total = vformat(out_buf, out, fmt, ap, MAX_OUTPUT_LEN);
  out[total] = '\0'; // null terminate the output buffer
  va_end(ap);
  return total;
}

/**
 * @brief snprintf function like sprintf, but writes at most n bytes (including the terminating null byte ('\0')) to the output buffer.
 * @param out pointer to the output buffer
 * @param n maximum number of bytes to write
 * @param fmt format string
 * @param ... variable arguments
 * @return the number of bytes printed (excluding the null byte used to end output to strings)
 * On truncation, the number of bytes (excluding the terminating null byte) which would have been written to the final string if enough space had been available is returned. Thus, a return value of n or more means that the output was truncated.  
 * On error, a negative value is returned, and errno is set to indicate the error.
 */
int snprintf(char *out, size_t n, const char *fmt, ...) {

  va_list ap;

  va_start(ap, fmt);
  int total = vformat(out_buf, out, fmt, ap, n);
  out[total] = '\0'; // null terminate the output buffer
  va_end(ap);
  return total;
}

/**
 * @brief vsnprintf like snprintf, but takes a va_list instead of a variable number of arguments.
 * @param out pointer to the output buffer
 * @param n maximum number of bytes to write
 * @param fmt format string
 * @param ap variable arguments list
 * @return the number of bytes printed (excluding the null byte used to end output to strings) 
 * On truncation, the number of bytes (excluding the terminating null byte) which would have been written to the final string if enough space had been available is returned. Thus, a return value of n or more means that the output was truncated.
 * On error, a negative value is returned, and errno is set to indicate the error.
 */
int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {

  int total = vformat(out_buf, out, fmt, ap, n);
  out[total] = '\0'; // null terminate the output buffer
  return total;
}

#endif
