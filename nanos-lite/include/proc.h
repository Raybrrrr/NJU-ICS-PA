#ifndef __PROC_H__
#define __PROC_H__

#include <common.h>
#include <memory.h>

#define STACK_SIZE (8 * PGSIZE)

#define PROT_R 0x1
#define PROT_W 0x2
#define PROT_X 0x4


typedef union {
  uint8_t stack[STACK_SIZE] PG_ALIGN;
  struct {
    Context *cp;
    AddrSpace as;
    // we do not free memory, so use `max_brk' to determine when to call _map()
    uintptr_t max_brk;
  };
} PCB;
Context *schedule(Context *prev);
extern PCB *current;
// 在 proc.h 中加入
void yield(void);
void switch_boot_pcb();
void naive_uload(PCB *pcb, const char *filename);
void context_uload(PCB *pcb, const char *filename, char *const argv[], char *const envp[]);
void context_kload(PCB *pcb, void (*entry)(void *), void *arg);
#endif
