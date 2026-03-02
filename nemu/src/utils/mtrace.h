#ifndef MTRACE_H
#define MTRACE_H

#include "common.h"   // word_t, paddr_t 等
#include <stdio.h>
#include <stdbool.h>

#ifdef CONFIG_MTRACE

// mtrace 开关和条件
extern bool mtrace_enabled;       // 全局开关
extern paddr_t mtrace_start;      // 追踪的起始地址
extern paddr_t mtrace_end;        // 追踪的结束地址

// 宏方便调用
#define MTRACE_COND(addr) \
    (mtrace_enabled && (addr) >= mtrace_start && (addr) <= mtrace_end)

#define MTRACE(fmt, ...) \
    do { \
        printf("[MTRACE] " fmt "\n", ##__VA_ARGS__); \
    } while(0)

#else

#define MTRACE_COND(addr) (0)
#define MTRACE(fmt, ...) do {} while(0)

#endif

// 初始化 mtrace 参数
void mtrace_init(paddr_t start, paddr_t end, bool enabled);

#endif
