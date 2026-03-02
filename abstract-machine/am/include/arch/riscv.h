#ifndef ARCH_H__
#define ARCH_H__

#ifdef __riscv_e
#define NR_REGS 16
#else
#define NR_REGS 32
#endif

struct Context {
  // TODO: fix the order of these members to match trap.S
  // uintptr_t mepc, mcause, gpr[NR_REGS], mstatus;
  // void *pdir;
  uintptr_t gpr[NR_REGS];   // gpr[0] ... gpr[NR_REGS-1], stored at offsets 0..(NR_REGS-1)*XLEN
  uintptr_t mcause;         // stored at offset NR_REGS * XLEN
  uintptr_t mstatus;        // stored at offset (NR_REGS+1) * XLEN
  uintptr_t mepc;           // stored at offset (NR_REGS+2) * XLEN
  void *pdir;
};

#ifdef __riscv_e
#define GPR1 gpr[15] // a5
#else
#define GPR1 gpr[17] // a7
#endif

// #define GPR2 gpr[0]
// #define GPR3 gpr[0]
// #define GPR4 gpr[0]
// #define GPRx gpr[0]
#define GPR2 gpr[10] // a0
#define GPR3 gpr[11] // a1
#define GPR4 gpr[12] // a2
#define GPRx gpr[10] // a0 用于返回值

#endif
