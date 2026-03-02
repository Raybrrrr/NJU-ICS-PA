#ifndef IRINGBUF_H
#define IRINGBUF_H

#include "common.h"   // 包含 word_t 等类型定义

#define IRINGBUF_SIZE 128

typedef struct {
    word_t pc;
    word_t inst;
    char disasm[64];  // 可选，用于反汇编字符串
} iringbuf_entry_t;

typedef struct {
    iringbuf_entry_t buf[IRINGBUF_SIZE];
    int head;   // 下一个写入的位置
    int count;  // 已写入条数
} iringbuf_t;

#ifdef CONFIG_ITRACE// 仅当 i-trace 开启时才声明
extern iringbuf_t iringbuf;

void iringbuf_init();
void iringbuf_add(word_t pc, word_t inst, const char *disasm);
void iringbuf_dump();
#else
// 空函数声明，避免隐式声明
static inline void iringbuf_init() { }
static inline void iringbuf_add(word_t pc, word_t inst, const char *disasm) { }
static inline void iringbuf_dump() { }
#endif // CONFIG_ITRACE
#endif


