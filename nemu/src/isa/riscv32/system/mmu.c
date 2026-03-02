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
#include <memory/vaddr.h>
#include <memory/paddr.h>

paddr_t isa_mmu_translate(vaddr_t vaddr, int len, int type) {
  uint32_t satp = cpu.satp;
  uint32_t pgdir_ppn = satp & 0x003fffff;
  paddr_t pgdir = pgdir_ppn << 12;

  int vpn1 = (vaddr >> 22) & 0x3ff;
  int vpn0 = (vaddr >> 12) & 0x3ff;
  int off  = vaddr & 0xfff;

  uint32_t pde = paddr_read(pgdir + vpn1 * 4, 4);
  assert(pde & 0x1);

  paddr_t pt = ((pde >> 10) << 12);

  uint32_t pte = paddr_read(pt + vpn0 * 4, 4);
  assert(pte & 0x1);

  paddr_t page = ((pte >> 10) << 12);

  return page + off;
}

