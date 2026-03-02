#include <am.h>
#include <riscv/riscv.h>
#include <klib.h>
#include <stdio.h>
#include <stdint.h> 
#include <syscall.h>


static Context* (*user_handler)(Event, Context*) = NULL;
void __am_get_cur_as(Context *c);
void __am_switch(Context *c);
Context* __am_irq_handle(Context *c) {
  printf("[DEBUG] current context pdir = %p\n", c->pdir);

  //printf("cause: %d\n", c->mcause);
  __am_get_cur_as(c);
  if (user_handler) {
    Event ev = {0};
    uint32_t cause = c->mcause ;

    switch (cause) {
     // case 8:  // ECALL from U-mode
      //case -1: ev.event = EVENT_YIELD;
      case 11:
      if (c->GPR1 == 0) {  // GPR1 是 a7/a5
        ev.event = EVENT_YIELD;
        //printf("Yield event detected in cause 11\n");
      } else {
        ev.event = EVENT_SYSCALL;}
      break;
      
      //case 11: ev.event = EVENT_YIELD; break;
      case 0:case 1:case 2:case 3:case 4:case 5:
      case 6:case 7:case 8:case 9:case 10:
      case 12:case 13:case 14:case 15:case 16:case 17:
      case 18:case 19:ev.event=EVENT_SYSCALL;break;

    default: 
      printf("Unhandled cause: %d\n", cause);
      putch('U'); // Unhandled
        ev.event = EVENT_ERROR; 
        break;

    }
    
    c = user_handler(ev, c);
    assert(c != NULL);
  }
  __am_switch(c);
  //printf("Exiting IRQ handler\n");
  return c;
}



extern void __am_asm_trap(void);

bool cte_init(Context*(*handler)(Event, Context*)) {
  //printf("Setting mtvec to %p\n", __am_asm_trap);
  // initialize exception entry
  asm volatile("csrw mtvec, %0" : : "r"(__am_asm_trap));


  // register event handler
  user_handler = handler;

  return true;
}

Context *kcontext(Area kstack, void (*entry)(void *), void *arg) {
  Context *ksp= (Context*)((uintptr_t)(kstack.end) - sizeof(Context));

  ksp -> mepc = (uintptr_t)entry;
  ksp -> mstatus = 0x1800;
  ksp -> gpr[10] = (uintptr_t)arg;
  return ksp;
}

void yield() {
#ifdef __riscv_e
  asm volatile("li a5, 0; ecall");
#else
  asm volatile("li a7, 0; ecall");
#endif
//asm volatile("ecall");
}

bool ienabled() {
  return false;
}

void iset(bool enable) {
}
