
// iringbuf.c
#include "iringbuf.h"
#include <stdio.h>
#include <string.h>

#ifdef CONFIG_ITRACE   // 仅当 i-trace 开启时才定义

iringbuf_t iringbuf;

void iringbuf_init() {
    memset(&iringbuf, 0, sizeof(iringbuf));
}

void iringbuf_add(word_t pc, word_t inst, const char *disasm) {
    iringbuf_entry_t *entry = &iringbuf.buf[iringbuf.head];
    entry->pc = pc;
    entry->inst = inst;
    if (disasm) {
        snprintf(entry->disasm, sizeof(entry->disasm), "%s", disasm);
    } else {
        entry->disasm[0] = '\0';
    }
    iringbuf.head = (iringbuf.head + 1) % IRINGBUF_SIZE;
    if (iringbuf.count < IRINGBUF_SIZE) {
        iringbuf.count++;
    }
}

void iringbuf_dump() {
    printf("=== iringbuf dump ===\n");
    int start = (iringbuf.count < IRINGBUF_SIZE) ? 0 : iringbuf.head;
    for (int i = 0; i < iringbuf.count; i++) {
        int idx = (start + i) % IRINGBUF_SIZE;
        iringbuf_entry_t *e = &iringbuf.buf[idx];
        printf("%s0x%08x: %08x  %s\n",
               (idx == (iringbuf.head + IRINGBUF_SIZE - 1) % IRINGBUF_SIZE) ? "--> " : "    ",
               e->pc, e->inst, e->disasm);
    }
    printf("====================\n");
}
#endif // CONFIG_ITRACE