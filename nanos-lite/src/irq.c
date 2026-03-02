#include <common.h>
#include <klib.h>
#include <am.h>
#include "syscall.h"
#include "proc.h"
//#include "syscall_handler.h"
// 声明 do_syscall，让 irq.c 知道它存在
void do_syscall(Context *c);

void irq_handle(Event e) {
#ifdef HAS_CTE
  if (e.event == EVENT_YIELD) {
    Log("Yield event detected.\n");
  }
#endif
}
static Context* do_event(Event e, Context* c) {
  switch (e.event) {

    case EVENT_YIELD:
      // ★★★ 核心：调度并返回新上下文
      //Log("_EVENT_YIELD recognized");
      return schedule(c);

    case EVENT_SYSCALL:
      do_syscall(c);
      return c;

    // native 模式下必须处理时钟中断
    case EVENT_IRQ_TIMER:
      return schedule(c);

    default:
      panic("Unhandled event ID = %d", e.event);
  }
}

// static Context* do_event(Event e, Context* c) {
//   switch (e.event) {
//     // case EVENT_YIELD:
//     //   Log("Handled EVENT_YIELD");
//     //   yield();
//     //   break;
//     // case EVENT_SYSCALL:
//     //   syscall_handler(c);
//     //   break;
//     //case 1:printf("event ID=%d\nc->GPRx=%d\n",e.event,c->GPRx);halt(0);printf("执行了halt之后");break;//EVENT_YIELD
//     case 1: return schedule(c);
//     case 2:do_syscall(c);  return c;
//     case 3:return c;
//     default: panic("Unhandled event ID = %d", e.event);
//   }

// }

void init_irq(void) {
  Log("Initializing interrupt/exception handler...");
  cte_init(do_event);
}
