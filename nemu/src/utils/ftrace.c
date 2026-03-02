// src/utils/ftrace.c
#define _GNU_SOURCE
#include "ftrace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <elf.h>
#include <errno.h>
#include "common.h"
#include "../include/memory/paddr.h"

//extern const uint32_t RESET_VECTOR;

#define MAX_FUNCS  4096
#define MAX_STACK_DEPTH 256

typedef struct {
  uint32_t addr;   // Value
  uint32_t size;   // Size
  char *name;      // pointer to malloc'd string
} func_sym_t;

static func_sym_t *funcs = NULL;
static int func_count = 0;
static bool enabled = false;

static uint32_t last_call_pc = 0;
static uint32_t ftrace_base_addr = 0; // ELF .text 段对应的 guest 地址偏移


/* call stack -- store return addresses and function names for nice printing */
typedef struct {
  uint32_t ret_addr;
  const char *func_name;
} call_frame_t;

static call_frame_t callstack[MAX_STACK_DEPTH];
static int call_depth = 0;

/* helpers for qsort by addr */
static int cmp_func(const void *a, const void *b) {
  const func_sym_t *fa = a, *fb = b;
  if (fa->addr < fb->addr) return -1;
  if (fa->addr > fb->addr) return 1;
  return 0;
}

// /* find function name containing addr (linear or binary search) */
// static const char *find_func_name(uint32_t addr) {
//   if (!funcs || func_count == 0) return "???";
//   int l = 0, r = func_count - 1;
//   while (l <= r) {
//     int m = (l + r) >> 1;
//     uint32_t a = funcs[m].addr;
//     uint32_t b = funcs[m].addr + funcs[m].size;
//     if (addr < a) { r = m - 1; }
//     else if (addr >= b) { l = m + 1; }
//     else return funcs[m].name;
//   }
//   return "???";
// }
static const char *find_func_name(uint32_t addr) {
    addr -= ftrace_base_addr;  // 对齐 ELF 符号地址

    int l = 0, r = func_count - 1;
    while (l <= r) {
        int m = (l + r) >> 1;
        uint32_t a = funcs[m].addr;
        uint32_t b = funcs[m].addr + funcs[m].size;
        if (addr < a) r = m - 1;
        else if (addr >= b) l = m + 1;
        else return funcs[m].name;
    }
    return "???";
}



/* parse ELF32: find .symtab and .strtab, collect FUNC entries */
void ftrace_init_from_elf(const char *elf_path) {
  fprintf(stderr, "[ftrace] Initializing with ELF: %s\n", elf_path);
  FILE *f = fopen(elf_path, "rb");
  if (!f) {
    fprintf(stderr, "ftrace: cannot open ELF %s: %s\n", elf_path, strerror(errno));
    return;
  }


  // read ELF header
  Elf32_Ehdr ehdr;
  if (fread(&ehdr, 1, sizeof(ehdr), f) != sizeof(ehdr)) { fclose(f); return; }
  if (memcmp(ehdr.e_ident, ELFMAG, SELFMAG) != 0) { fclose(f); return; }
  fprintf(stderr, "[ftrace] ELF magic OK. Section count=%d\n", ehdr.e_shnum);
  if (ehdr.e_ident[EI_CLASS] != ELFCLASS32) { fclose(f); return; }

  // read section headers
  Elf32_Shdr *shdrs = malloc(ehdr.e_shentsize * ehdr.e_shnum);
  fseek(f, ehdr.e_shoff, SEEK_SET);
  if (fread(shdrs, ehdr.e_shentsize, ehdr.e_shnum, f) != ehdr.e_shnum) {
    fclose(f);
    free(shdrs);
    return;
  }

  // read section header string table to get section names
  Elf32_Shdr sh_str = shdrs[ehdr.e_shstrndx];
  char *shstrtab = malloc(sh_str.sh_size);
  fseek(f, sh_str.sh_offset, SEEK_SET);
  if (fread(shstrtab, 1, sh_str.sh_size, f) != sh_str.sh_size) {
    fclose(f);
    free(shdrs);
    free(shstrtab);
    return;
  }

  // find .symtab and .strtab
//   Elf32_Shdr *sym_sh = NULL;
//   Elf32_Shdr *str_sh = NULL;
//   for (int i = 0; i < eh.e_shnum; i++) {
//     const char *sname = shstrtab + shdrs[i].sh_name;
//     if (strcmp(sname, ".symtab") == 0) sym_sh = &shdrs[i];
//     if (strcmp(sname, ".strtab") == 0) str_sh = &shdrs[i];
//   }
//   if (!sym_sh || !str_sh) {
//     free(shstrtab); free(shdrs); fclose(f);
//     fprintf(stderr, "ftrace: no .symtab/.strtab in %s\n", elf_path);
//     return;
//   }
    int text_idx = -1, sym_idx = -1, str_idx = -1;
    for (int i = 0; i < ehdr.e_shnum; i++) {
        const char *sname = shstrtab + shdrs[i].sh_name;
        if (strcmp(sname, ".text") == 0) text_idx = i;
        else if (strcmp(sname, ".symtab") == 0) sym_idx = i;
        else if (strcmp(sname, ".strtab") == 0) str_idx = i;
    }
    if (text_idx < 0 || sym_idx < 0 || str_idx < 0) { fclose(f); free(shdrs); free(shstrtab); return; }

    ftrace_base_addr = RESET_VECTOR - shdrs[text_idx].sh_addr;

  // read string table
  Elf32_Shdr *str_sh = &shdrs[str_idx];
  char *strtab = malloc(str_sh->sh_size);
  fseek(f, str_sh->sh_offset, SEEK_SET);
  if (fread(strtab, 1, str_sh->sh_size, f) != str_sh->sh_size) {
    fclose(f);
    free(strtab);
    return;
  }

  // read symtab entries
  Elf32_Shdr *sym_sh = &shdrs[sym_idx];
  int sym_count = sym_sh->sh_size / sizeof(Elf32_Sym);
  Elf32_Sym *syms = malloc(sym_sh->sh_size);
  fseek(f, sym_sh->sh_offset, SEEK_SET);
  if (fread(syms, 1, sym_sh->sh_size, f) != sym_sh->sh_size) {
    fclose(f);
    free(syms);
    return;
  }

  // collect FUNC entries
  funcs = malloc(sizeof(func_sym_t) * MAX_FUNCS);
  func_count = 0;
  for (int i = 0; i < sym_count && func_count < MAX_FUNCS; i++) {
    Elf32_Sym *s = &syms[i];
    if (ELF32_ST_TYPE(s->st_info) == STT_FUNC && s->st_shndx != SHN_UNDEF && s->st_value != 0) {
      const char *name = strtab + s->st_name;
      funcs[func_count].addr = (uint32_t)s->st_value;
      funcs[func_count].size = (uint32_t)s->st_size;
      funcs[func_count].name = strdup(name ? name : "???");
      func_count++;
    }
  }

  // sort by addr for binary-search
  qsort(funcs, func_count, sizeof(func_sym_t), cmp_func);

  // cleanup
  free(syms);
  free(strtab);
  free(shstrtab);
  free(shdrs);
  fclose(f);

  enabled = true;
  call_depth = 0;
  fprintf(stderr, "ftrace: loaded %d functions from %s\n", func_count, elf_path);
}
// void ftrace_init_from_elf(const char *elf_file) {
//     FILE *fp = fopen(elf_file, "rb");
//     assert(fp);

//     // 读取 ELF header
//     Elf32_Ehdr ehdr;
//     fread(&ehdr, sizeof(ehdr), 1, fp);
    
//     // 读取 section headers
//     Elf32_Shdr shdrs[ehdr.e_shnum];
//     fseek(fp, ehdr.e_shoff, SEEK_SET);
//     fread(shdrs, sizeof(Elf32_Shdr), ehdr.e_shnum, fp);

//     // 找到 .text 段
//     int text_idx = -1;
//     for (int i = 0; i < ehdr.e_shnum; i++) {
//         if (/* shdrs[i] 对应 .text 段 */) {
//             text_idx = i;
//             break;
//         }
//     }
//     assert(text_idx >= 0);

//     // 计算偏移：guest PC - ELF虚拟地址
//     ftrace_base_addr = RESET_VECTOR - shdrs[text_idx].sh_addr;

//     // 解析符号表
//     // funcs[m].addr = original ELF symbol addr
//     // 不用修改，查找时会自动偏移
//     load_elf_symbols(fp, shdrs, ehdr.e_shnum);
    
//     fclose(fp);
// }


void ftrace_fini(void) {
  if (!enabled) return;
  fprintf(stderr, "[ftrace] Cleaning up. Releasing %d symbols.\n", func_count);
  for (int i = 0; i < func_count; i++) free(funcs[i].name);
  free(funcs);
  funcs = NULL;
  func_count = 0;
  enabled = false;
  fprintf(stderr, "[ftrace] Done.\n");
}

/* RISC-V utility: extract fields (RV32I) */
static inline uint32_t get_opcode(uint32_t inst) { return inst & 0x7f; }
static inline uint32_t get_rd(uint32_t inst) { return (inst >> 7) & 0x1f; }
static inline uint32_t get_funct3(uint32_t inst) { return (inst >> 12) & 0x7; }
static inline uint32_t get_rs1(uint32_t inst) { return (inst >> 15) & 0x1f; }
/* get 20-bit imm for J-type (jal) and sign extend */
static int32_t get_imm_j(uint32_t inst) {
  int32_t imm = ((inst >> 31) & 1) << 20;
  imm |= ((inst >> 21) & 0x3ff) << 1;
  imm |= ((inst >> 20) & 1) << 11;
  imm |= ((inst >> 12) & 0xff) << 12;
  // sign extend 21-bit
  if (imm & (1 << 20)) imm |= ~((1 << 21) - 1);
  return imm;
}
/* I-type immediate (e.g., jalr) sign extend */
static int32_t get_imm_i(uint32_t inst) {
  int32_t imm = (int32_t)inst >> 20; // arithmetic shift keeps sign
  return imm;
}

/* Architecture specific registers: RA = x1 */
#define REG_RA 1
#define REG_ZERO 0

/* We cannot always evaluate target for jalr unless we know registers.
   This version provides two APIs: one using regs[] (called from exec path that has regs),
   one without regs (will treat jalr calls/returns conservatively). */

void ftrace_handle_instr_with_regs(uint32_t pc, uint32_t inst, uint32_t regs[]) {
  if (!enabled) return;
  if (pc == last_call_pc) return; // 避免重复打印
  last_call_pc = pc;
  uint32_t opc = get_opcode(inst);

  // JAL (direct)
  if (opc == 0x6f) { // JAL
    uint32_t rd = get_rd(inst);
    if (rd == REG_RA) { // call
      int32_t imm = get_imm_j(inst);
      uint32_t target = pc + imm;
      const char *tname = find_func_name(target);
      // print call
      for (int i = 0; i < call_depth; i++) fprintf(stderr, "  ");
      fprintf(stderr, "%08x: call [%s@0x%08x]\n", pc, tname, target);
      if (call_depth < MAX_STACK_DEPTH - 1) {
        callstack[call_depth].ret_addr = pc + 4; // return goes to next ip (assuming normal)
        callstack[call_depth].func_name = tname;
        call_depth++;
      }
      return;
    }
  } else if (opc == 0x67) { // JALR (I-type)
    uint32_t rd = get_rd(inst);
    uint32_t rs1 = get_rs1(inst);
    int32_t imm = get_imm_i(inst);
    uint32_t targ = (uint32_t)((int32_t)regs[rs1] + imm);
    if (rd == REG_RA) {
      // indirect call (jalr rd=ra)
      const char *tname = find_func_name(targ);
      for (int i = 0; i < call_depth; i++) fprintf(stderr, "  ");
      fprintf(stderr, "%08x: call [%s@0x%08x]\n", pc, tname, targ);
      if (call_depth < MAX_STACK_DEPTH - 1) {
        callstack[call_depth].ret_addr = pc + 4;
        callstack[call_depth].func_name = tname;
        call_depth++;
      }
      return;
    } else if (rd == REG_ZERO && rs1 == REG_RA) {
      // ret: jalr x0, ra, imm
      // return target computed from regs[RA] + imm
      //uint32_t ret_addr = targ;
      // pop matching frame if any
      if (call_depth > 0) {
        const char *fname = callstack[call_depth - 1].func_name;
        call_depth--;
        for (int i = 0; i < call_depth; i++) fprintf(stderr, "  ");
        fprintf(stderr, "%08x: ret  [%s]\n", pc, fname);
      } else {
        for (int i = 0; i < call_depth; i++) fprintf(stderr, "  ");
        fprintf(stderr, "%08x: ret  [unknown]\n", pc);
      }
      return;
    }
  }
  // other instructions: ignore
}

/* If we don't have registers available, handle only JAL (direct) and treat others conservatively */
void ftrace_handle_instr(uint32_t pc, uint32_t inst) {
  if (!enabled) return;
  uint32_t opc = get_opcode(inst);
  if (opc == 0x6f) { // JAL
    uint32_t rd = get_rd(inst);
    if (rd == REG_RA) {
      int32_t imm = get_imm_j(inst);
      uint32_t target = pc + imm;
      const char *tname = find_func_name(target);
      for (int i = 0; i < call_depth; i++) fprintf(stderr, "  ");
      fprintf(stderr, "%08x: call [%s@0x%08x]\n", pc, tname, target);
      if (call_depth < MAX_STACK_DEPTH - 1) {
        callstack[call_depth].ret_addr = pc + 4;
        callstack[call_depth].func_name = tname;
        call_depth++;
      }
    }
  }
  // cannot accurately detect ret/calls via jalr w/o regs
}

bool ftrace_enabled(void) { return enabled; }
