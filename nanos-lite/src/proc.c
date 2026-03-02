#include <proc.h>

extern Area heap;

#define MAX_NR_PROC 4

void context_kload(PCB *pcb, void (*entry)(void *), void *arg);
void context_uload(PCB *pcb, const char *filename, char *const argv[], char *const envp[]);
uintptr_t loader(PCB *pcb, const char *filename);

static PCB pcb[MAX_NR_PROC] __attribute__((used)) = {};
static PCB pcb_boot = {};
PCB *current = NULL;

void switch_boot_pcb() {
  current = &pcb_boot;
}

void hello_fun(void *arg) {
  int j = 1;
  while (1) {
    Log("Hello World from Nanos-lite with arg '%p' for the %dth time!", (uintptr_t)arg, j);
    j ++;
    yield();
  }
}
// 它不是在 “初始化进程系统,只是 “告诉 Nanos-lite：你要跑哪个程序”
void init_proc() {
  //context_kload(&pcb[0], hello_fun, "PROC-0");
  //context_uload(&pcb[0], "/bin/hello");
  //context_kload(&pcb[1], hello_fun, "PROC-1");
  //context_uload(&pcb[1], "/bin/pal");

  // char *argv[] = {"pal", "--skip", NULL};  // argv[0] 通常是程序名
  // char *envp[] = {NULL};   
  // context_uload(&pcb[0], "/bin/pal", argv, envp);

  // char *argv[] = {"/bin/exec-test", "1", NULL};
  // char *envp[] = {NULL};         
  // context_uload(&pcb[0], "/bin/exec-test", argv, envp);

  //char *argv[] = {"/bin/menu", NULL};
  //char *envp[] = {NULL};
  //context_uload(&pcb[0], "/bin/menu", argv, envp);

  char *argv[] = {"dummy", NULL};  // argv[0] 通常是程序名
  char *envp[] = {NULL};           // 目前环境变量为空
  context_uload(&pcb[0], "/bin/dummy", argv, envp);

  switch_boot_pcb();


  Log("Initializing processes...");
  yield();
  //naive_uload(NULL, NULL);
  // load program here
  //naive_uload(NULL, "/bin/hello");
  //Log("load elf: buf=%d, seg.addr=%d, size=%d", buf, ph.vaddr, ph.memsz);

  //naive_uload(&pcb[0], "/bin/file-test");
  
  // 加载第一个进程为 timer-test
 // naive_uload(&pcb[0], "/bin/timer-test");
  // naive_uload(&pcb[0], "/bin/event-test");
 // naive_uload(&pcb[0], "/bin/bmp-test");
 //naive_uload(&pcb[0], "/bin/nslider");
 //naive_uload(&pcb[0], "/bin/menu");
 //naive_uload(&pcb[0], "/bin/nterm");
 //naive_uload(&pcb[0], "/bin/bird");
 //naive_uload(&pcb[0], "/bin/pal");
  //current = &pcb[0];


}

void context_kload(PCB *pcb, void (*entry)(void *), void *arg) {
  Area area;
  area.start = pcb->stack;
  area.end = pcb->stack  + STACK_SIZE;
  pcb->cp = kcontext(area, entry, arg);
}
// void context_uload(PCB *pcb, const char *filename, 
//   char *const argv[], char *const envp[]) {

//   // ========== 1. 加载 ELF ==========
//   uintptr_t entry = loader(pcb, filename);

//   // ========== 2. 分配新的用户栈（关键修改）==========
//   // 使用 new_page() 分配 32KB (8 pages) 的用户栈
//   void *user_stack = new_page(8);  // 8 * 4KB = 32KB
  
//   Area stack;
//   stack.start = user_stack;
//   stack.end   = user_stack + 8 * PGSIZE;  // 32KB

//   uintptr_t sp = (uintptr_t)stack.end;

//   // ========== 3. 统计 argc / envc ==========
//   int argc = 0, envc = 0;
//   while (argv && argv[argc]) argc++;
//   while (envp && envp[envc]) envc++;

//   // ========== 4. 计算栈空间 ==========
//   uintptr_t size = 0;

//   size += sizeof(uintptr_t);               // argc
//   size += sizeof(uintptr_t) * (argc + 1);  // argv[]
//   size += sizeof(uintptr_t) * (envc + 1);  // envp[]

//   for (int i = 0; i < argc; i++) size += strlen(argv[i]) + 1;
//   for (int i = 0; i < envc; i++) size += strlen(envp[i]) + 1;

//   size = (size + 0xF) & ~0xF;   // 16字节对齐
//   sp -= size;

//   // ========== 5. 开始布局 ==========
//   uintptr_t *base = (uintptr_t *)sp;

//   // argc
//   base[0] = argc;

//   // argv / envp 指针区域
//   uintptr_t *argv_ptr = base + 1;
//   uintptr_t *envp_ptr = argv_ptr + argc + 1;

//   // 字符串区在最后
//   char *str = (char *)base;
//   str += sizeof(uintptr_t);
//   str += sizeof(uintptr_t) * (argc + 1);
//   str += sizeof(uintptr_t) * (envc + 1);

//   // ========== 6. 拷贝 argv ==========
//   for (int i = 0; i < argc; i++) {
//     strcpy(str, argv[i]);
//     argv_ptr[i] = (uintptr_t)str;
//     str += strlen(argv[i]) + 1;
//   }
//   argv_ptr[argc] = 0;

//   // ========== 7. 拷贝 envp ==========
//   for (int i = 0; i < envc; i++) {
//     strcpy(str, envp[i]);
//     envp_ptr[i] = (uintptr_t)str;
//     str += strlen(envp[i]) + 1;
//   }
//   envp_ptr[envc] = 0;

//   // 调试输出（可选）
//   printf("\n===== ULOAD STACK CHECK =====\n");
//   printf("New user stack: %p - %p\n", stack.start, stack.end);
//   printf("sp = %p\n", (void *)sp);
//   printf("argc = %lu\n", base[0]);
  
//   for (int i = 0; i < argc; i++) {
//     printf("argv[%d] = %s\n", i, (char *)argv_ptr[i]);
//   }
//   printf("=============================\n\n");
  
//   // ========== 8. 建立上下文 ==========
//   pcb->cp = ucontext(&pcb->as, stack, (void (*)())entry);

//   pcb->cp->GPRx = sp;   // 给 _start 的参数
//   pcb->cp->gpr[2] = sp; // 用户栈指针
// }
void context_uload(PCB *pcb, const char *filename,
  char *const argv[], char *const envp[]) {

    protect(&pcb->as);
    printf("[DEBUG] PCB->as.ptr = %p\n", pcb->as.ptr);
    // ========== 1. 统计 argc/envc ==========
    int argc = 0, envc = 0;
    if (argv) {
    while (argv[argc]) argc++;
    }
    if (envp) {
    while (envp[envc]) envc++;
    }
    // ========== 2. 计算内核临时区需要的大小并用 new_page 分配（不释放） ==========
    uintptr_t tmp_size = 0;
    tmp_size += sizeof(char *) * (argc + 1);
    tmp_size += sizeof(char *) * (envc + 1);
    for (int i = 0; i < argc; i++) tmp_size += strlen(argv[i]) + 1;
    for (int i = 0; i < envc; i++) tmp_size += strlen(envp[i]) + 1;
    tmp_size = (tmp_size + 0xF) & ~((uintptr_t)0xF);

    int tmp_pages = (tmp_size + PGSIZE - 1) / PGSIZE;
    if (tmp_pages == 0) tmp_pages = 1;

    char *ktmp = (char *)new_page(tmp_pages); // 临时内核缓冲区（不释放）
    memset(ktmp, 0, tmp_pages * PGSIZE);

    // 布局内核临时区
    char **kargv = (char **)ktmp;
    char **kenvp = (char **)(ktmp + sizeof(char *) * (argc + 1));
    char *kstr = ktmp + sizeof(char *) * (argc + 1) + sizeof(char *) * (envc + 1);

    // 拷贝 argv 到内核临时区（必须在 loader 之前）
    for (int i = 0; i < argc; i++) {
    size_t l = strlen(argv[i]) + 1;
    memcpy(kstr, argv[i], l);
    kargv[i] = kstr;
    kstr += l;
    }
    kargv[argc] = NULL;

    // 拷贝 envp
    for (int i = 0; i < envc; i++) {
    size_t l = strlen(envp[i]) + 1;
    memcpy(kstr, envp[i], l);
    kenvp[i] = kstr;
    kstr += l;
    }
    kenvp[envc] = NULL;

    // ========== 3. 加载 ELF（可能重建地址空间） ==========
    uintptr_t entry = loader(pcb, filename);

    // ========== 4. 为新进程分配用户栈（new_page） ==========
    const int stack_pages = 8; // 8 * PGSIZE = 32KB
    void *user_stack = new_page(stack_pages);
    map(&pcb->as, pcb->as.area.end - 8 * PGSIZE, user_stack, 0b111);  // 映射到用户栈

    Area stack;
    stack.start = user_stack;
    stack.end   = (void *)((char *)user_stack + stack_pages * PGSIZE);

    // 注意：不要盲目赋值给 pcb->stack（如果 PCB 中有适当字段可保存则按那个字段保存）
    // pcb->stack = ...  // <- 如果 pcb->stack 是数组，这里不能赋值

    uintptr_t sp = (uintptr_t)stack.end;

    // ========== 5. 计算用户栈所需空间并布局 ==========
    uintptr_t usr_size = 0;
    usr_size += sizeof(uintptr_t);               // argc
    usr_size += sizeof(uintptr_t) * (argc + 1);  // argv[]
    usr_size += sizeof(uintptr_t) * (envc + 1);  // envp[]


    for (int i = 0; i < argc; i++) usr_size += strlen(kargv[i]) + 1;
    for (int i = 0; i < envc; i++) usr_size += strlen(kenvp[i]) + 1;
    usr_size = (usr_size + 0xF) & ~((uintptr_t)0xF);
    sp-=512;
    sp -= usr_size;

    uintptr_t *base = (uintptr_t *)sp;
    base[0] = argc;

    uintptr_t *argv_ptr = base + 1;
    uintptr_t *envp_ptr = argv_ptr + (argc + 1);

    char *ustr = (char *)base;
    ustr += sizeof(uintptr_t);
    ustr += sizeof(uintptr_t) * (argc + 1);
    ustr += sizeof(uintptr_t) * (envc + 1);

    // 写入 argv 字符串到用户栈（直接 memcpy 到新分配的用户栈内存）
    for (int i = 0; i < argc; i++) {
    size_t l = strlen(kargv[i]) + 1;
    memcpy((void *)ustr, kargv[i], l);
    argv_ptr[i] = (uintptr_t)ustr;
    ustr += l;
    }
    argv_ptr[argc] = 0;

    // 写入 envp
    for (int i = 0; i < envc; i++) {
    size_t l = strlen(kenvp[i]) + 1;
    memcpy((void *)ustr, kenvp[i], l);
    envp_ptr[i] = (uintptr_t)ustr;
    ustr += l;
    }
    envp_ptr[envc] = 0;

    // 可选调试输出
    printf("\n===== ULOAD STACK CHECK =====\n");
    printf("New user stack: %p - %p\n", stack.start, stack.end);
    printf("sp = %p\n", (void *)sp);
    printf("argc = %lu\n", base[0]);
    for (int i = 0; i < argc; i++) {
    printf("argv[%d] = %s\n", i, (char *)argv_ptr[i]);
    }
    printf("=============================\n\n");

    // ========== 6. 建立上下文 ==========
    pcb->cp = ucontext(&pcb->as, stack, (void (*)())entry);
    //pcb->cp->GPRx = sp;   // _start 使用的 argc/argv
    pcb->cp->gpr[2] = sp; // 用户 sp
    pcb->cp->pdir = pcb->as.ptr;   // <--- 把 PCB 的地址空间页表指针传给用户上下文
    printf("[DEBUG] ucontext entry=%p sp=%p\n", entry, (void*)sp);

    // 这里我们不释放临时页（PA 中可不实现 free_page）
}

Context* schedule(Context *prev) {
  //Log("schedule: prev=%p current=%p", prev, current);
  if (current != NULL && current != &pcb_boot) {
    current->cp = prev;
  }

  current = &pcb[0];
 // Log("switch to current=%p cp=%p", current, current->cp);

  return current->cp;
}


// Context* schedule(Context *prev) {
  
//    // 1. 如果是用户态 trap，保存用户上下文
//   //  if (prev->gpr[2] != 0) {
//   //   current->cp = prev;   // 只有用户 Context 才保存
//   // }

//   // // 2. 永远返回当前进程的“用户 Context”
//   current->cp = prev; 
//   current = &pcb[0];
//   // // 在两个进程之间切换
//   // if (current == &pcb[0]) {
//   //   current = &pcb[1];
//   // } else {
//   //   current = &pcb[0];
//   // }

//   return current->cp;
// }
