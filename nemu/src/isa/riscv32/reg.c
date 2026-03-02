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
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "local-include/reg.h"

const char *regs[] = {
  "$0", "ra", "sp", "gp", "tp", "t0", "t1", "t2",
  "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5",
  "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7",
  "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"
};

void isa_reg_display() {
  for (int i = 0; i < 32; i++) {
      printf("%s = 0x%08x\t%d\n", reg_name(i), gpr(i), gpr(i));
      if ((i+1) % 8 == 0) printf("\n");
  }
  printf("pc = 0x%08x\n", cpu.pc);
}

word_t isa_reg_str2val(const char *s, bool *success) {
  *success = true;

    // 通用寄存器 a0~a7
    if (strncmp(s, "a", 1) == 0) {
        int num = atoi(s + 1);
        if (num >= 0 && num <= 7) return cpu.gpr[10 + num];
    }
    // t0~t6
    else if (strncmp(s, "t", 1) == 0) {
        int num = atoi(s + 1);
        if (num >= 0 && num <= 2) return cpu.gpr[5 + num];     // t0~t2 = x5~x7
        else if (num >= 3 && num <= 6) return cpu.gpr[28 + (num-3)]; // t3~t6 = x28~x31

    }
    // s0~s11
    else if (strncmp(s, "s", 1) == 0) {
        int num = atoi(s + 1);
        if (num >= 0 && num <= 11) {
            if (num == 0) return cpu.gpr[8];       // s0/fp=8
            else return cpu.gpr[8 + num];          // s1~s11=9~19
        }
    }
    else if (strcmp(s, "zero") == 0) return cpu.gpr[0];
    else if (strcmp(s, "ra") == 0) return cpu.gpr[1];
    else if (strcmp(s, "sp") == 0) return cpu.gpr[2];
    else if (strcmp(s, "gp") == 0) return cpu.gpr[3];
    else if (strcmp(s, "tp") == 0) return cpu.gpr[4];
    else if (strcmp(s, "pc") == 0) return cpu.pc;

    *success = false;
  return 0;
}
