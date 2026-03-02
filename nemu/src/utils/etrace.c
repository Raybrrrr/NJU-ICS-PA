#include <cpu/ifetch.h>
#include <cpu/cpu.h>
#include <common.h>
#include "etrace.h"
void etrace_log(word_t epc, word_t cause, word_t tval) {
#ifdef CONFIG_ETRACE
  printf("etrace: epc = 0x%08x  cause = %u  tval = 0x%08x\n",
         epc, cause, tval);
#endif
}
