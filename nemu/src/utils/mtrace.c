#include "mtrace.h"

#ifdef CONFIG_MTRACE
bool mtrace_enabled = false;
paddr_t mtrace_start = 0;
paddr_t mtrace_end   = 0;

void mtrace_init(paddr_t start, paddr_t end, bool enabled) {
    mtrace_start = start;
    mtrace_end = end;
    mtrace_enabled = enabled;
    if (enabled) {
        printf("[MTRACE] enabled, track range: 0x%08x - 0x%08x\n",
            (unsigned)mtrace_start, (unsigned)mtrace_end);
    }
}
#endif
