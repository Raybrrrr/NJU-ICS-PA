#ifndef FTRACE_H
#define FTRACE_H

#include <stdint.h>
#include <stdbool.h>
#include <common.h>
#include <elf.h>

void ftrace_init_from_elf(const char *elf_path); // 解析 ELF，填充符号表
void ftrace_fini(void);                          // 释放资源
void ftrace_handle_instr(uint32_t pc, uint32_t inst); // 在 exec_once 中调用 (若需要寄存器值时另见说明)
void ftrace_handle_instr_with_regs(uint32_t pc, uint32_t inst, uint32_t regs[]); // 可选，提供寄存器值
bool ftrace_enabled(void);

#endif
