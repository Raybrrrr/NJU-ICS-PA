/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <isa.h>
#include "../../utils/etrace.h"


word_t isa_raise_intr(word_t NO, vaddr_t epc) {
  //printf("[isa_raise_intr] NO=%u, epc=0x%x, mtvec=0x%x\n", (unsigned)NO, (unsigned)epc, (unsigned)cpu.csr.mtvec);
  /* TODO: Trigger an interrupt/exception with ``NO''.
   * Then return the address of the interrupt/exception vector.
   */
   if(NO==0){
    epc+=4;
    }
   cpu.csr.mcause = NO ;  // 设置异常类型
   cpu.csr.mepc = epc;   // 设置触发异常的指令地址
   // 调试输出
   //printf("Exception raised: mcause=0x%08x, mepc=0x%08x, mtvec=0x%08x\n", 
    // cpu.csr.mcause, cpu.csr.mepc, cpu.csr.mtvec);
    #ifdef CONFIG_ETRACE
    etrace_log(epc, NO, cpu.csr.mtval);
    #endif

   return cpu.csr.mtvec; // 返回异常入口地址，cpu_exec 会跳转到这里
}

word_t isa_query_intr() {
  return INTR_EMPTY;
}
