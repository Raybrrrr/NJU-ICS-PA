#include <common.h>
#include "syscall.h"
#include <am.h>
#include <klib.h>
#include <amdev.h> 
#include <fs.h>
#include <stdint.h>
#include "proc.h"

extern void putch(char c);
// #include <monitor.h>   // _halt()
// #include <fs.h>        // fs_write()

#if CONFIG_STRACE
extern Finfo file_table[];
static const char *syscall_names[] = {
  [SYS_exit]        = "exit",
  [SYS_yield]       = "yield",
  [SYS_open]        = "open",
  [SYS_read]        = "read",
  [SYS_write]       = "write",
  [SYS_kill]        = "kill",
  [SYS_getpid]      = "getpid",
  [SYS_close]       = "close",
  [SYS_lseek]       = "lseek",
  [SYS_brk]         = "brk",
  [SYS_fstat]       = "fstat",
  [SYS_time]        = "time",
  [SYS_signal]      = "signal",
  [SYS_execve]      = "execve",
  [SYS_fork]        = "fork",
  [SYS_link]        = "link",
  [SYS_unlink]      = "unlink",
  [SYS_wait]        = "wait",
  [SYS_times]       = "times",
  [SYS_gettimeofday]= "gettimeofday",
};
#endif

// ====== heap management ======
static uintptr_t program_break = 0; // 全局记录 program break

static uintptr_t sys_brk(uintptr_t addr) {
  if (program_break == 0) {
    extern char _end;
    program_break = (uintptr_t)&_end;
  }
  if (addr == 0) return program_break; // 查询当前 break
  uintptr_t old_brk = program_break;
  program_break = addr;                // 调整 break
  return old_brk;     
}


// struct timeval {
//   unsigned long tv_sec;  // 秒
//   unsigned long tv_usec; // 微秒
// };
// int _gettimeofday(struct timeval *tv, void *tz) {
//   if (tv) {
//     tv->tv_sec = 0;
//     tv->tv_usec = 0;
//   }
//   return 0;
// }
struct timeval {
  unsigned long tv_sec;
  unsigned long tv_usec;
};

struct timezone {
  int tz_minuteswest; // 与 UTC 的分钟差
  int tz_dsttime;     // 夏令时调整
};

static uintptr_t sys_gettimeofday(uintptr_t *a) {
  struct timeval* tv = (struct timeval*)a[1];
  struct timezone* tz = (struct timezone*)a[2];

  // AM_TIMER_UPTIME 返回从系统启动到现在的微秒数
  uint64_t us = io_read(AM_TIMER_UPTIME).us;

  if (tv != NULL) {
      tv->tv_sec  = us / 1000000;  // 秒
      tv->tv_usec = us % 1000000;  // 微秒
  }

  if (tz != NULL) {
      tz->tz_minuteswest = 0; // 暂时不实现时区
      tz->tz_dsttime = 0;     // 不支持夏令时
  }

  return 0; // 成功
}
void nterm_entry(void *arg) {
  naive_uload(NULL, "/bin/nterm");
}



// #define MAX_ARG 16
// #define MAX_ARG_LEN 128
// #define MAX_PATH_LEN 128

// static char kfilename[MAX_PATH_LEN];
// static char kargv_buf[MAX_ARG][MAX_ARG_LEN];
// static char *kargv[MAX_ARG];


void do_syscall(Context *c) {
  uintptr_t a[4];
  a[0] = c->GPR1;//系统调用号
  a[1] = c->GPR2;
  a[2] = c->GPR3;
  a[3] = c->GPR4;
  uintptr_t ret  = 0;
  // // Debug: print every syscall arrival and args
  // Log("[do_syscall] syscall_id=%d, arg1=0x%08x, arg2=0x%08x, arg3=0x%08x\n",
  //   (int)a[0], (unsigned)a[1], (unsigned)a[2], (unsigned)a[3]);
//   #if CONFIG_STRACE
//   if (a[0] < sizeof(syscall_names)/sizeof(syscall_names[0])) {
//     printf("[strace] %s(%d, %p, %d) -> %d\n",
//       syscall_names[a[0]], (unsigned long)a[1],
//       (unsigned long)a[2], (unsigned long)a[3],
//       (unsigned long)ret);

//   }
// #endif
#if CONFIG_STRACE
  // syscall name
  const char *name = (a[0] < sizeof(syscall_names)/sizeof(syscall_names[0]))
                      ? syscall_names[a[0]]
                      : "UNKNOWN";

  // fd → filename 映射
  const char *fname = NULL;
  if (a[0] == SYS_open) {
    // open 的第一个参数是 path (char*)
    fname = (const char *)a[1];
  } 
  else if (a[0] == SYS_read || a[0] == SYS_write || a[0] == SYS_lseek || a[0] == SYS_close) {
    int fd = (int)a[1];
    if (fd >= 0 && fd < NR_FILES ) {
      fname = file_table[fd].name;
    }
  }

  // 打印格式
  if (fname)
    printf("[strace] %s(fd=%d \"%s\", %p, %ld) -> %ld\n",
           name, (int)a[1], fname, (void*)a[2], (long)a[3], (long)ret);
  else
    printf("[strace] %s(%ld, %p, %ld) -> %ld\n",
           name, (long)a[1], (void*)a[2], (long)a[3], (long)ret);
#endif


  //printf("执行到do_syscall,此时根据c->GPR1的值来判断属于哪个系统调用 c->GPR1=a7=%d\n",a[0]);

  switch (a[0]) {
    case SYS_exit:
    halt(a[1]);
      //naive_uload(NULL, "/bin/nterm");
      //context_kload(current, nterm_entry,NULL);
      //yield(); // 切换到 PCB
      
      if (ret < 0) {
          // 如果加载失败，强制 halt
          c->GPRx = -1;
          halt(c->GPRx);
      }
  
      break;
      
    case SYS_yield:
      yield();
      break;

    case SYS_open:
      ret = fs_open((const char*)a[1], a[2], a[3]);
      //Log("[syscall] SYS_open returns fd=%d", ret);
      break;

    case SYS_read:
      ret = fs_read(a[1], (void*)a[2], a[3]);
      break;

    case SYS_write: {
      ret= fs_write(a[1], (void*)a[2], a[3]);
      break;
    }

    case SYS_close:
      ret = fs_close(a[1]);
      break;

    case SYS_lseek: {
      int fd = (int)a[1];
      size_t off = (size_t)a[2];
      int wh = (int)a[3];
     // Log("SYS_lseek: fd=%d, off=%ld, whence=%d\n", fd, (long)off, wh);
      ret = fs_lseek(fd, off, wh);
     // Log("[syscall] SYS_lseek fs_lseek returned: %ld", (long)ret);
      break;
    }

    case SYS_brk:{
      ret = sys_brk(a[1]);
      break;
    }
    // case SYS_execve:
    //   const char *filename = (const char *)a[1];
    //   Log("execve('%s')\n", filename);
    //   // execve 成功不会返回
    //   naive_uload(NULL, filename);
    
    //   // 如果执行成功，这里不会执行；失败才返回 -1
    //   ret = -1;
    //   switch_boot_pcb();
    //   yield();
    //   break;

  //  case SYS_execve: {

  //     uintptr_t user_ptr = a[1];        // 用户态传来的指针
  //     char kname[256];
  //     int i;
  //     const char *p = (const char *)user_ptr;

  //     for (i = 0; i < (int)sizeof(kname) - 1; i++) {
  //       kname[i] = p[i];
  //       if (kname[i] == '\0') break;
  //     }
  //     kname[(i < (int)sizeof(kname) - 1) ? i : (int)sizeof(kname) - 1] = '\0';

  //     Log("[syscall] execve: user_ptr=0x%08x, filename_kernel='%s'\n", (unsigned)user_ptr, kname);
    
  //     if (kname[0] == '\0') {
  //       Log("[syscall] execve: empty filename, return -1\n");
  //       ret = -1;
  //       break;
  //     }
    
  //     // 加载新的程序（成功则不会返回）
  //     naive_uload(NULL, kname);
  //     Log("[syscall] naive_uload returned for '%s' (load failed)\n", kname);
  //     // naive_uload 失败才会返回
  //     ret = -1;
  //     break;
  //   }
    case SYS_execve: {
      const char *filename = (const char *)a[1];
      char *const *uargv = (char *const *)a[2];
      char *const *uenvp = (char *const *)a[3];
    
     
      // Log("SYS_execve enter");
      // Log("  filename user ptr = %p", filename);
      // Log("  argv user ptr = %p", uargv);

      // =============================
      // 1. 从用户空间复制到内核
      // =============================
      #define MAX_ARG 16
      static char *kargv[MAX_ARG];
      static char *kenvp[MAX_ARG];

      int argc = 0, envc = 0;

      if (uargv) {
        while (uargv[argc] && argc < MAX_ARG - 1) {
          size_t len = strlen(uargv[argc]) + 1;
          char *p = new_page((len + PGSIZE - 1) / PGSIZE);
          memcpy(p, uargv[argc], len);
          kargv[argc] = p;
          argc++;
        }
      }
      kargv[argc] = NULL;
    
      if (uenvp) {
        while (uenvp[envc] && envc < MAX_ARG - 1) {
          size_t len = strlen(uenvp[envc]) + 1;
          char *p = new_page((len + PGSIZE - 1) / PGSIZE);
          memcpy(p, uenvp[envc], len);
          kenvp[envc] = p;
          envc++;
        }
      }
      kenvp[envc] = NULL;
    
      // Log("execve argc = %d", argc);
      // for (int i = 0; i < argc; i++) {
      //   Log("kargv[%d] = %s", i, kargv[i]);
      // }
      context_uload(current, filename, kargv, kenvp);
    
      // 切到新程序
      switch_boot_pcb();
      //Log("execve finished, jump to new program");
      yield();
    
      panic("should not reach here");
      break;
    }
    

  
    case SYS_gettimeofday: {
      uintptr_t a[3];
      a[0] = c->GPR1; // syscall number
      a[1] = c->GPR2; // tv
      a[2] = c->GPR3; // tz
      ret = sys_gettimeofday(a);
      break;
    }

    default:
      panic("Unhandled syscall ID = %d", a[0]);
  }
  c->GPRx = ret; 

  #if CONFIG_STRACE
  if (a[0] < sizeof(syscall_names)/sizeof(syscall_names[0])) {
    printf("[strace] %p -> %d\n", syscall_names[a[0]], (unsigned long)ret);
  }
  #endif
}

//     uintptr_t sysno = c->GPR1;
//     uintptr_t arg0  = c->GPR2;
//    // uintptr_t arg1  = c->GPR3;
//    //uintptr_t arg2  = c->GPR4;
//     uintptr_t ret   = 0;

//     switch (sysno) {
//         case SYS_yield:
//             yield();
//             break;
//         case SYS_exit:
//             halt(arg0);
//             break;
//         // case SYS_write:
//         //     ret = fs_write((int)arg0, (void*)arg1, (size_t)arg2);
//         //     break;
//         // case SYS_gettimeofday:
//         //     ret = _gettimeofday((struct timeval*)arg0, (struct timezone*)arg1);
//         //     break;
//         default:
//             panic("Unhandled syscall ID = %d", sysno);
//     }

//     c->GPRx = ret; // 返回值
// }
