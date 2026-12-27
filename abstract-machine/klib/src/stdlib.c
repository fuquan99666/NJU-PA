#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <limits.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)
static unsigned long int next = 1;

int rand(void) {
  // RAND_MAX assumed to be 32767
  next = next * 1103515245 + 12345;
  return (unsigned int)(next/65536) % 32768;
}

void srand(unsigned int seed) {
  next = seed;
}

int abs(int x) {
  return (x < 0 ? -x : x);
}

int atoi(const char* nptr) {
  int x = 0;
  while (*nptr == ' ') { nptr ++; }
  while (*nptr >= '0' && *nptr <= '9') {
    x = x * 10 + *nptr - '0';
    nptr ++;
  }
  return x;
}

void itoa(int value, char *str, int base, bool is_unsigned) {
  // now only support base 10
  if (base != 10 && base != 16) {
    panic("itoa only support base 10 and 16");
  }

  unsigned int u_num;
  char *p = str;
  char *start;

  if (is_unsigned) {
    u_num = (unsigned int)value;
  } else {
    if (value < 0) {
      *p++ = '-';
      u_num = (unsigned int)(-value); 
    } else {
      u_num = value;
    }
  }

  if (base == 10) {

    start = p;
    
    while(true) {
      *p++ = '0' + u_num % 10;
      u_num /= 10;
      if (u_num == 0) {
        break;
      }
    }
  } else if (base == 16) {
    // convert a number to a string in hex format 
    *p++ = '0';
    *p++ = 'x';
    start = p;
    
    while(true) {
      int digit = value % 16;
      if (digit < 10) {
        *p++ = '0' + digit;
      } else {
        *p++ = 'a' + digit - 10;
      }
      value /= 16;
      if (value == 0) {
        break;
      }
    }
  }
  *p = '\0';
  // reverse the string
  char *end = p - 1;
  while (start < end) {
    char tmp = *start;
    *start++ = *end;
    *end-- = tmp;
  }
}

// We use a temp variable addr to store the current heap address
static void* addr = NULL;

void *malloc(size_t size) {
  // On native, malloc() will be called during initializaion of C runtime.
  // Therefore do not call panic() here, else it will yield a dead recursion:
  //   panic() -> putchar() -> (glibc) -> malloc() -> panic()
//#if !(defined(__ISA_NATIVE__) && defined(__NATIVE_USE_KLIB__))
  //panic("Not implemented");
//#endif
  //return NULL;

  if (addr == NULL) {
    addr = (void *)heap.start;
  }

  // For simplicity, the easiest way to implement 
  // the return value of malloc() is aligned to ALIGN

  addr = (void *)(((uintptr_t)addr + ALIGN - 1) & ~(ALIGN - 1));
  addr += size;
  return addr - size;

}

void free(void *ptr) {
  // No operation ... 
}

#endif
