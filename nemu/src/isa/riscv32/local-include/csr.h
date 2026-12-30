#ifndef __RISCV_CSR_H__
#define __RISCV_CSR_H__

#include <common.h>
#include <isa.h>

enum {
  CSR_MSTATUS = 0x300,
  CSR_MTVEC   = 0x305,
  CSR_MEPC    = 0x341,
  CSR_MCAUSE  = 0x342,
};

static inline word_t csr_read(uint32_t csr) {
  switch (csr) {
    case CSR_MSTATUS: return cpu.csr.mstatus;
    case CSR_MTVEC:   return cpu.csr.mtvec;
    case CSR_MEPC:    return cpu.csr.mepc;
    case CSR_MCAUSE:  return cpu.csr.mcause;
    default: panic("unsupported CSR read: 0x%03x", csr);
  }
}

static inline void csr_write(uint32_t csr, word_t val) {
  switch (csr) {
    case CSR_MSTATUS: cpu.csr.mstatus = val; break;
    case CSR_MTVEC:   cpu.csr.mtvec = val; break;
    case CSR_MEPC:    cpu.csr.mepc = val; break;
    case CSR_MCAUSE:  cpu.csr.mcause = val; break;
    default: panic("unsupported CSR write: 0x%03x", csr);
  }
}

#endif