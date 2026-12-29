#include <am.h>
#include <nemu.h>

void __am_timer_init() {
}

void __am_timer_uptime(AM_TIMER_UPTIME_T *uptime) {
  // here we want to get the uptime of the system, actually we try to do it with nemu backend implementation
  // in nemu.h and riscv.h, we can find some useful IO functions, e.g. inb, outb, inw, outw, RTC_ADDR...

  uint32_t b = inl(RTC_ADDR + 4);
  uint32_t a = inl(RTC_ADDR );
  uint64_t us = ((uint64_t)b << 32) | a;
  uptime->us = us;
}

void __am_timer_rtc(AM_TIMER_RTC_T *rtc) {
  rtc->second = 0;
  rtc->minute = 0;
  rtc->hour   = 0;
  rtc->day    = 0;
  rtc->month  = 0;
  rtc->year   = 1900;
}
