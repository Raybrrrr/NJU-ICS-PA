#include <am.h>
#include <nemu.h>
#include <klib.h>

static AddrSpace kas = {};
static void* (*pgalloc_usr)(int) = NULL;
static void (*pgfree_usr)(void*) = NULL;
static int vme_enable = 0;

static Area segments[] = {      // Kernel memory mappings
  NEMU_PADDR_SPACE
};
#define XLEN 4            // riscv32
#define NR_REGS 32        // 或者根据你的 Context 定义
//#define CONTEXT_SIZE ((NR_REGS + 4) * XLEN)


#define USER_SPACE RANGE(0x40000000, 0x80000000)

static inline void set_satp(void *pdir) {
  uintptr_t mode = 1ul << (__riscv_xlen - 1);
  //uintptr_t mode = 1u << 31;   // Sv32
  asm volatile("csrw satp, %0" : : "r"(mode | ((uintptr_t)pdir >> 12)));
}

static inline uintptr_t get_satp() {
  uintptr_t satp;
  asm volatile("csrr %0, satp" : "=r"(satp));
  return satp << 12;
}

bool vme_init(void* (*pgalloc_f)(int), void (*pgfree_f)(void*)) {
  pgalloc_usr = pgalloc_f;
  pgfree_usr = pgfree_f;

  kas.ptr = pgalloc_f(PGSIZE);

  int i;
  for (i = 0; i < LENGTH(segments); i ++) {
    void *va = segments[i].start;
    for (; va < segments[i].end; va += PGSIZE) {
      map(&kas, va, va, 0);
    }
  }

  set_satp(kas.ptr);
  vme_enable = 1;

  return true;
}

void protect(AddrSpace *as) {
  PTE *updir = (PTE*)(pgalloc_usr(PGSIZE));
  as->ptr = updir;
  as->area = USER_SPACE;
  as->pgsize = PGSIZE;
  // map kernel space
  memcpy(updir, kas.ptr, PGSIZE);
}

void unprotect(AddrSpace *as) {
}

void __am_get_cur_as(Context *c) {
  c->pdir = (vme_enable ? (void *)get_satp() : NULL);
  printf("switch to satp = %p\n", c->pdir);

}

void __am_switch(Context *c) {
  if (vme_enable && c->pdir != NULL) {
    set_satp(c->pdir);
  }
}

void map(AddrSpace *as, void *va, void *pa, int prot) {
  PTE *pgdir = (PTE *)as->ptr;//取页目录

  uintptr_t v = (uintptr_t)va;
  uintptr_t p = (uintptr_t)pa;

  int vpn1 = (v >> 22) & 0x3ff;//高十位 页目录索引
  int vpn0 = (v >> 12) & 0x3ff;//页表索引

  // 1️ 找二级页表
  if (!(pgdir[vpn1] & 0x1)) {
    PTE *pt = (PTE *)pgalloc_usr(PGSIZE);//不存在就申请一页新的物理页
    pgdir[vpn1] = ((uintptr_t)pt >> 12 << 10) | 0x1;
  }

  // 2️拿到二级页表基址
  PTE *pt = (PTE *)((pgdir[vpn1] >> 10) << 12);

  // 3️填 PTE
  pt[vpn0] = ((p >> 12) << 10) | 0x1;
}

Context* ucontext(AddrSpace *as, Area kstack, void *entry) {
  Context *cp = (Context*)((uintptr_t)(kstack.end) - sizeof(Context));
  cp->pdir = as->ptr;  // 保存当前进程的页表指针
  cp->mepc = (uintptr_t)entry;
  cp->mstatus = 0x1800; // 设置 M-status
  cp->gpr[2] = (uintptr_t)kstack.end;  // sp
  return cp;
}

// Context *ucontext(AddrSpace *as, Area kstack, void *entry) {
//   Context *cp = (Context*)((uintptr_t)(kstack.end) - CONTEXT_SIZE);
//   uintptr_t sp =(uintptr_t) kstack.end;
  
//   cp -> gpr[2] = sp;
//   //ksp -> gpr[10] = (uintptr_t)arg;
//   cp -> mepc = (uintptr_t)entry;
//   cp -> mstatus = 0x1800;

//   //cp -> next_priv = 1;
//   cp -> pdir = as -> ptr;

//   return cp;
// }
