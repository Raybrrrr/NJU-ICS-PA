#include <proc.h>
#include <elf.h>
#include <am.h>      
#include <klib.h>    // memcpy, memset, Log, panic, assert
#include <common.h>  // ramdisk helpers are in other file
#include <fs.h>
#include <string.h>
#include <stdint.h>
#include <memory.h>
#define PTE_V 0x01
#define PTE_R 0x02
#define PTE_W 0x04
#define PTE_X 0x08
#define PTE_U 0x10
#define PTE_A 0x40
#define PTE_D 0x80
/* EXPECT_TYPE 根据当前编译目标选择 */
#if defined(__ISA_AM_NATIVE__)
# define EXPECT_TYPE EM_X86_64
#elif defined(__ISA_X86__)
# define EXPECT_TYPE EM_386
#elif defined(__ISA_RISCV32__)
# define EXPECT_TYPE EM_RISCV
#elif defined(__ISA_MIPS32__)
# define EXPECT_TYPE EM_MIPS
#else
# error "Unsupported ISA for loader"
#endif

#ifdef __LP64__
# define Elf_Ehdr Elf64_Ehdr
# define Elf_Phdr Elf64_Phdr
#else
# define Elf_Ehdr Elf32_Ehdr
# define Elf_Phdr Elf32_Phdr
#endif


// uintptr_t loader(PCB *pcb, const char *filename) {
//   Elf_Ehdr ehdr;
//   int fd = fs_open(filename, 0, 0);
//   if (fd == -1) panic("Invalid filename for loader: %s\n", filename);

//   // 读取 ELF 头
//   fs_read(fd, &ehdr, sizeof(Elf_Ehdr));

//   // 读取所有 Program Header
//   Elf_Phdr phdrs[ehdr.e_phnum];
//   fs_read(fd, phdrs, sizeof(Elf_Phdr) * ehdr.e_phnum);

//   // 遍历每一个 PHDR
//   for (size_t i = 0; i < ehdr.e_phnum; ++i) {
//     if (phdrs[i].p_type == PT_LOAD) {
//       // 1. 把文件指针移动到当前段的 offset
//       fs_lseek(fd, phdrs[i].p_offset, SEEK_SET);
//       // 2. 分配物理页并映射到用户虚拟地址空间
//       void *pa = new_page(1);  // 分配物理页
//       map(&pcb->as, (void *)phdrs[i].p_vaddr, (void *)pa, PROT_R | PROT_W | PROT_X);

//       // 3. 把文件内容读入到物理页
//       fs_read(fd, pa, phdrs[i].p_filesz);

//       // 4. 清空未用的 BSS 段
//       memset((void *)(phdrs[i].p_vaddr + phdrs[i].p_filesz),
//               0,
//               phdrs[i].p_memsz - phdrs[i].p_filesz);
//     }
//   }

//   // 返回 ELF 的入口地址
//   return ehdr.e_entry;
// }

// uintptr_t loader(PCB *pcb, const char *filename) {
//   Elf_Ehdr eh;
//   Elf_Phdr ph;

//   int fd = fs_open(filename, 0, 0);
//   assert(fd >= 0);

//   assert(fs_read(fd, &eh, sizeof(eh)) == sizeof(eh));
//   assert(*(uint32_t *)eh.e_ident == 0x464c457f);

//   for (int i = 0; i < eh.e_phnum; i++) {
//     fs_lseek(fd, eh.e_phoff + i * eh.e_phentsize, SEEK_SET);
//     assert(fs_read(fd, &ph, sizeof(ph)) == sizeof(ph));

//     if (ph.p_type != PT_LOAD) continue;

//     uintptr_t seg_start = ph.p_vaddr;
//     uintptr_t seg_end   = ph.p_vaddr + ph.p_memsz;

//     uintptr_t va = ROUNDDOWN(seg_start, PGSIZE);

//     while (va < seg_end) {
//       void *pa = new_page(1);
//       memset(pa, 0, PGSIZE);

//       map(&pcb->as, (void *)va, pa,
//           PTE_R | PTE_W | PTE_X | PTE_U);

//       // ========== 关键：本页和文件的交集 ==========
//       uintptr_t file_start = ph.p_vaddr;
//       uintptr_t file_end   = ph.p_vaddr + ph.p_filesz;

//       uintptr_t copy_start = va > file_start ? va : file_start;
//       uintptr_t copy_end   = (va + PGSIZE) < file_end ? (va + PGSIZE) : file_end;

//       if (copy_start < copy_end) {
//         uintptr_t off = copy_start - file_start;
//         uintptr_t len = copy_end - copy_start;

//         fs_lseek(fd, ph.p_offset + off, SEEK_SET);
//         assert(fs_read(fd, pa + (copy_start - va), len) == len);
//       }

//       va += PGSIZE;
//     }

//     pcb->max_brk = seg_end;
//   }

//   fs_close(fd);
//   return eh.e_entry;
// }

uintptr_t loader(PCB *pcb, const char *filename) {

  int fd = fs_open(filename, 0, 0);
  if(fd < 0) panic("loader: invalid filename %s", filename);

  Elf_Ehdr elf;
  assert(fs_read(fd, &elf, sizeof(elf)) == sizeof(elf));
  assert(*(uint32_t *)elf.e_ident == 0x464c457f); // ELF magic number
  printf("[loader] filename=%s, e_entry=0x%x, phnum=%d, phoff=0x%x\n",
    filename, elf.e_entry, elf.e_phnum, elf.e_phoff);

  // 遍历所有 program header
  for(int i = 0; i < elf.e_phnum; i++) {
    Elf_Phdr phdr;
    fs_lseek(fd, elf.e_phoff + i * elf.e_phentsize, SEEK_SET);
    assert(fs_read(fd, &phdr, sizeof(phdr)) == sizeof(phdr));
    // Debug output for each program header
    printf("[loader] PHDR %d: type=0x%x, vaddr=0x%x, filesz=0x%x, memsz=0x%x, flags=0x%x\n",
    i, phdr.p_type, phdr.p_vaddr, phdr.p_filesz, phdr.p_memsz, phdr.p_flags);

    if(phdr.p_type != PT_LOAD) continue;

    uintptr_t file_offset = phdr.p_offset;
    uintptr_t virt_addr   = phdr.p_vaddr;
    uintptr_t file_size   = phdr.p_filesz;
    uintptr_t mem_size    = phdr.p_memsz;

    // 按页加载
    uintptr_t page_start = ROUNDDOWN(virt_addr, PGSIZE);
    uintptr_t page_end   = ROUNDUP(virt_addr + mem_size, PGSIZE);

    for(uintptr_t addr = page_start; addr < page_end; addr += PGSIZE) {
      void *paddr = new_page(1);     // 分配物理页
      paddr -= PGSIZE;               // new_page 返回页末地址，需要调整到页起始
      memset(paddr, 0, PGSIZE);      // 清零

      // 文件内容在当前页中的实际范围
      uintptr_t page_file_start = (addr < virt_addr) ? virt_addr : addr;
      uintptr_t page_file_end = (addr + PGSIZE > virt_addr + file_size) ? virt_addr + file_size : addr + PGSIZE;

      if (page_file_start < page_file_end) {
        uintptr_t paddr_offset = page_file_start - addr;
        fs_lseek(fd, file_offset + (page_file_start - virt_addr), SEEK_SET);
        size_t n = page_file_end - page_file_start;
        assert(fs_read(fd, paddr + paddr_offset, n) == n);
      }
      // 映射到用户虚拟地址空间，prot 暂不使用，直接传 0
      map(&pcb->as, (void *)addr, paddr, 0b111);
      printf("[DEBUG] mapped VA=0x%x -> PA=%p\n", addr, paddr);
    }
  }
  uintptr_t stack_size = STACK_SIZE;
  uintptr_t stack_va = (uintptr_t)pcb->as.area.end - stack_size;
  
  for(uintptr_t addr = stack_va; addr < (uintptr_t)pcb->as.area.end; addr += PGSIZE) {
      void *paddr = new_page(1);  // 每次分配一页
      memset(paddr, 0, PGSIZE);
      map(&pcb->as, (void*)addr, paddr, 0b111);  // 映射到用户虚拟地址空间
  }
  
  // // 分配用户栈
  // void *stack_page = new_page(STACK_SIZE / PGSIZE);  // 按页分配
  // stack_page -= STACK_SIZE;
  // memset(stack_page, 0, STACK_SIZE);
  // printf("[loader] user stack: vaddr=[0x%x,0x%x), paddr=%p\n",
  //   pcb->as.area.end - STACK_SIZE, pcb->as.area.end, stack_page);

  // map(&pcb->as, (void *)(pcb->as.area.end - STACK_SIZE), stack_page, 0b111);

  assert(fs_close(fd) == 0);
  return elf.e_entry;
}


void naive_uload(PCB *pcb, const char *filename) {
  uintptr_t entry = loader(pcb, filename);
 printf("[loader] naive_uload entry=%p\n", entry);

  Log("Jump to entry = %x", entry);
  ((void(*)())entry) ();
}





// static uintptr_t loader(PCB *pcb, const char *filename) {
  
//   int fd = fs_open(filename, 0, 0);
//   if (fd < 0) {
//     panic("should not reach here");
//   }
//   Elf_Ehdr elf;
 
//   assert(fs_read(fd, &elf, sizeof(elf)) == sizeof(elf));
//   // 检查魔数
//   assert(*(uint32_t *)elf.e_ident == 0x464c457f);
  
//   Elf_Phdr phdr;
//   for (int i = 0; i < elf.e_phnum; i++) {
//     uint32_t base = elf.e_phoff + i * elf.e_phentsize;
 
//     fs_lseek(fd, base, 0);
//     assert(fs_read(fd, &phdr, elf.e_phentsize) == elf.e_phentsize);
    
//     // 需要装载的段
//     if (phdr.p_type == PT_LOAD) {
 
//       char * buf_malloc = (char *)malloc(phdr.p_filesz);
 
//       fs_lseek(fd, phdr.p_offset, 0);
//       assert(fs_read(fd, buf_malloc, phdr.p_filesz) == phdr.p_filesz);
      
//       memcpy((void*)phdr.p_vaddr, buf_malloc, phdr.p_filesz);
//       memset((void*)phdr.p_vaddr + phdr.p_filesz, 0, phdr.p_memsz - phdr.p_filesz);
      
//       free(buf_malloc);
//     }
//   }
 
//   assert(fs_close(fd) == 0);
  
//   return elf.e_entry;
// }








// extern void* new_page(size_t);

// extern void map(AddrSpace *as, void *va, void *pa, int prot);

// static uintptr_t loader(PCB *pcb, const char *filename) {
//   Elf_Ehdr ehdr;
// // 打开文件
// int fd = fs_open(filename, 0, 0);//文件描述符fd  
// if (fd < 0) panic("Invalid filename for loader: %s\n", filename);

// // 读取 ELF 文件头
// fs_read(fd, &ehdr, sizeof(Elf_Ehdr));
// assert(ehdr.e_ident[0] == 0x7f && ehdr.e_ident[1] == 'E' &&
//        ehdr.e_ident[2] == 'L' && ehdr.e_ident[3] == 'F');


  
// //把所有 program header 读进内存
//   for (int i = 0; i < ehdr.e_phnum; i++) {
//     Elf_Phdr phdr;
//     fs_lseek(fd, ehdr.e_phoff + i * ehdr.e_phentsize, 0);//移动文件指针到第 i 个程序头位置
//     fs_read(fd, &phdr, sizeof(Elf_Phdr));//读取一个程序头到 phdr

//     if (phdr.p_type != PT_LOAD) continue;//只加载可加载段

//     uintptr_t seg_start = phdr.p_vaddr & ~(PGSIZE - 1);
//     uintptr_t seg_end   = (phdr.p_vaddr + phdr.p_memsz + PGSIZE - 1) & ~(PGSIZE - 1);
//     uintptr_t file_off  = phdr.p_offset;
//     size_t filesz       = phdr.p_filesz;
//     //size_t memsz        = phdr.p_memsz;

//     uintptr_t va = seg_start;
//     while (va < seg_end) {
//       char *page = new_page(1); // 分配一页并清零
//       if (pcb) map(&pcb->as, (void*)va, page, 0b111); // 可读写执行

//       // 从文件读取数据到页
//       fs_lseek(fd, file_off & ~(PGSIZE - 1), 0);
//       size_t copy_start = (file_off & (PGSIZE - 1));
//       size_t copy_len   = PGSIZE - copy_start;
//       if (copy_len > filesz) copy_len = filesz;

//       fs_read(fd, page + copy_start, copy_len);

//       filesz -= copy_len;
//       file_off += copy_len;
//       va += PGSIZE;
//     }

//     // 清零未被文件覆盖的内存
//     if (pcb) {
//       uintptr_t zero_start = phdr.p_vaddr + phdr.p_filesz;
//       uintptr_t zero_end   = phdr.p_vaddr + phdr.p_memsz;
//       while (zero_start < zero_end) {
//         size_t len = zero_end - zero_start;
//         if (len > PGSIZE) len = PGSIZE;
//         memset((char*)zero_start, 0, len);
//         zero_start += len;
//       }
//     } else {
//       memset((void*)(phdr.p_vaddr + phdr.p_filesz), 0, phdr.p_memsz - phdr.p_filesz);
//     }
//   }

//   fs_close(fd);
//   return ehdr.e_entry;
// }
