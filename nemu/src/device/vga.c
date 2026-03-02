/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

// #include <common.h>
// #include <device/map.h>
// #define VGASYNC_ADDR  (CONFIG_VGA_CTL_MMIO + 0x8)

// #define SYNC_REG_OFFSET 4  // VGACTL_ADDR + 4 对应 sync 寄存器
// #define VGASYNC_OFFSET   8  // 控制寄存器之后第 8 字节作为额外的 sync MMIO（选用）
// #define SCREEN_W (MUXDEF(CONFIG_VGA_SIZE_800x600, 800, 400))
// #define SCREEN_H (MUXDEF(CONFIG_VGA_SIZE_800x600, 600, 300))



// static uint32_t screen_width() {
//   return MUXDEF(CONFIG_TARGET_AM, io_read(AM_GPU_CONFIG).width, SCREEN_W);
// }

// static uint32_t screen_height() {
//   return MUXDEF(CONFIG_TARGET_AM, io_read(AM_GPU_CONFIG).height, SCREEN_H);
// }

// static uint32_t screen_size() {
//   return screen_width() * screen_height() * sizeof(uint32_t);
// }

// static void *vmem = NULL;
// static uint32_t *vgactl_port_base = NULL;
// static uint32_t *sync_reg = NULL;  // 新增同步寄存器

// #ifdef CONFIG_VGA_SHOW_SCREEN
// #ifndef CONFIG_TARGET_AM
// #include <SDL2/SDL.h>

// static SDL_Renderer *renderer = NULL;
// static SDL_Texture *texture = NULL;

// static void init_screen(void) __attribute__((unused));
// static void init_screen() {
//   SDL_Window *window = NULL;
//   char title[128];
//   sprintf(title, "%s-NEMU", str(__GUEST_ISA__));
//   SDL_Init(SDL_INIT_VIDEO);
//   SDL_CreateWindowAndRenderer(
//       SCREEN_W * (MUXDEF(CONFIG_VGA_SIZE_400x300, 2, 1)),
//       SCREEN_H * (MUXDEF(CONFIG_VGA_SIZE_400x300, 2, 1)),
//       0, &window, &renderer);
//   SDL_SetWindowTitle(window, title);
//   texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
//       SDL_TEXTUREACCESS_STATIC, SCREEN_W, SCREEN_H);
//   SDL_RenderPresent(renderer);
// }

// static inline void update_screen() {
//   if (!renderer || !texture) return; // 安全检查
//   SDL_UpdateTexture(texture, NULL, vmem, SCREEN_W * sizeof(uint32_t));
//   SDL_RenderClear(renderer);
//   SDL_RenderCopy(renderer, texture, NULL, NULL);
//   SDL_RenderPresent(renderer);
// }
// #else
// static void init_screen() {}

// static inline void update_screen() {
//   io_write(AM_GPU_FBDRAW, 0, 0, vmem, screen_width(), screen_height(), true);
// }
// #endif
// #else
// /* 如果没有 GUI 显示，提供空实现，避免未定义 */
// static void init_screen() {}
// static inline void update_screen() {}
// #endif

// void vga_update_screen() {
//   //printf("vga_update_screen called, vgactl_port_base=%p, vmem=%p\n", vgactl_port_base, vmem);
//   if (!vgactl_port_base || !vmem) return;

// #ifdef CONFIG_VGA_SHOW_SCREEN
// #ifndef CONFIG_TARGET_AM
//   if (!renderer || !texture) return;
// #endif
//   if (vgactl_port_base[1]) {       // SYNC_REG
//       printf("sync requested, updating screen\n");
//       update_screen();
//       vgactl_port_base[1] = 0;     // clear sync
//   }
// #endif
//   // TODO: call `update_screen()` when the sync register is non-zero,
//   // then zero out the sync register
// }


// /* 回调必须匹配 io_callback_t: void (*)(uint32_t addr, int len, bool is_write) */
// static void sync_mmio_cb(uint32_t addr, int len, bool is_write) {
//   if (!is_write) return;  /* 只在写操作时处理 */
//   /* addr 是 MMIO 的绝对地址，计算偏移到 vgactl 基址 */
//   uintptr_t offset = addr - CONFIG_VGA_CTL_MMIO;

//   if (offset == VGASYNC_OFFSET) {
//     /* sync_reg 已映射到我们的内存，读出写入的值 */
//     uint32_t val = *(uint32_t *)sync_reg;
//     if (val) {
//       /* 若写入非零值则触发刷新 */
//       vgactl_port_base[1] = 1;
//       vga_update_screen();
//       /* 清零映射的 sync_reg（与 AM 期望行为一致） */
//       *(uint32_t *)sync_reg = 0;
//     }
//   } else {
//     /* 其他偏移写入（很少发生），写入到映射内存以便可由 guest 读取 */
//     uint32_t *p = (uint32_t *)((uint8_t *)vgactl_port_base + offset);
//     *p = 0; /* 或按需要设置 */
//   }
// }

// void init_vga() {
//   /* 分配控制寄存器空间（8 字节：0..3 width/height, 4..7 reserved/sync） */
//   vgactl_port_base = (uint32_t *)new_space(8);
//   vgactl_port_base[0] = (screen_width() << 16) | screen_height();
//   vgactl_port_base[1] = 0;

//   /* 分配帧缓冲 */
//   vmem = new_space(screen_size());

//   /* 分配单独的同步寄存器映射（也可以直接把 sync 放到 vgactl_port_base[1]） */
//   sync_reg = (uint32_t *)new_space(4);
//   *sync_reg = 0;

// #ifdef CONFIG_HAS_PORT_IO
//   add_pio_map ("vgactl", CONFIG_VGA_CTL_PORT, vgactl_port_base, 8, NULL);
// #else
//   /* 将控制寄存器和 vmemory 注册（vgactl 的回调可以为 NULL，因为我们用单独的 sync 回调） */
//   add_mmio_map("vgactl", CONFIG_VGA_CTL_MMIO, vgactl_port_base, 8, NULL);
// #endif

//   /* 注册帧缓冲 mmio（vmem） */
//   add_mmio_map("vmem", CONFIG_FB_ADDR, vmem, screen_size(), NULL);

//   /* 注册单独的同步寄存器 mmio，并把回调设置为 sync_mmio_cb（签名匹配） */
//   add_mmio_map("vga-sync", CONFIG_VGA_CTL_MMIO + VGASYNC_OFFSET, sync_reg, 4, sync_mmio_cb);

//   /* 初始化显示（若启用）并清空帧缓冲 */
//   IFDEF(CONFIG_VGA_SHOW_SCREEN, init_screen());
//   IFDEF(CONFIG_VGA_SHOW_SCREEN, memset(vmem, 0, screen_size()));
// }

// static void sync_mmio_write(uint32_t offset, int len) {
//   if (*(uint32_t *)(sync_reg) == 1) {
//       vga_update_screen(); // 刷新屏幕
//       *(uint32_t *)(sync_reg) = 0; // 清零
//   }
// }
// void init_vga() {
//   vgactl_port_base = (uint32_t *)new_space(8);
//   vmem = new_space(screen_size());
//   sync_reg = (uint32_t *)new_space(4);  // 同步寄存器

//   add_mmio_map("vgactl", CONFIG_VGA_CTL_MMIO, vgactl_port_base, 8, NULL);
//   add_mmio_map("vmem", CONFIG_FB_ADDR, vmem, screen_size(), NULL);

//   // 🆕 同步寄存器地址 = 控制寄存器之后的偏移（例如 0xa0000108）
//   add_mmio_map("vga-sync", CONFIG_VGA_CTL_MMIO + 0x8, sync_reg, 4, sync_mmio_write);
// }

// void init_vga() {
//   printf("init_vga: vgactl_port_base=%p, vmem=%p\n", vgactl_port_base, vmem);

//   vgactl_port_base = (uint32_t *)new_space(8);
//   vgactl_port_base[0] = (screen_width() << 16) | screen_height();
// #ifdef CONFIG_HAS_PORT_IO
//   add_pio_map ("vgactl", CONFIG_VGA_CTL_PORT, vgactl_port_base, 8,NULL);
// #else
//   add_mmio_map("vgactl", CONFIG_VGA_CTL_MMIO, vgactl_port_base, 8,NULL);
//   #endif
//   add_mmio_map("vga-sync", VGASYNC_ADDR, sync_reg, 4, sync_mmio_write);


//   vmem = new_space(screen_size());
//   add_mmio_map("vmem", CONFIG_FB_ADDR, vmem, screen_size(), NULL);
//   IFDEF(CONFIG_VGA_SHOW_SCREEN, init_screen());
//   IFDEF(CONFIG_VGA_SHOW_SCREEN, memset(vmem, 0, screen_size()));
// }
// void vga_sync() {
//   uint32_t *fb = (uint32_t *)VGAMEM_ADDR; // vmem 起始地址
//   int w = 400, h = 300; // VGA 模拟分辨率
//   for (int y = 0; y < h; y++) {
//       for (int x = 0; x < w; x++) {
//           draw_pixel(x, y, fb[y*w + x]); // draw_pixel 是 NEMU 中实际绘制接口
//       }
//   }
// }

#include <common.h>
#include <device/map.h>

#define SCREEN_W (MUXDEF(CONFIG_VGA_SIZE_800x600, 800, 400))
#define SCREEN_H (MUXDEF(CONFIG_VGA_SIZE_800x600, 600, 300))

static uint32_t screen_width() {
  return MUXDEF(CONFIG_TARGET_AM, io_read(AM_GPU_CONFIG).width, SCREEN_W);
}

static uint32_t screen_height() {
  return MUXDEF(CONFIG_TARGET_AM, io_read(AM_GPU_CONFIG).height, SCREEN_H);
}

static uint32_t screen_size() {
  return screen_width() * screen_height() * sizeof(uint32_t);
}

static void *vmem = NULL;
static uint32_t *vgactl_port_base = NULL;

#ifdef CONFIG_VGA_SHOW_SCREEN
#ifndef CONFIG_TARGET_AM
#include <SDL2/SDL.h>

static SDL_Renderer *renderer = NULL;
static SDL_Texture *texture = NULL;

static void init_screen() {
  SDL_Window *window = NULL;
  char title[128];
  sprintf(title, "%s-NEMU", str(__GUEST_ISA__));
  SDL_Init(SDL_INIT_VIDEO);
  SDL_CreateWindowAndRenderer(
      SCREEN_W * (MUXDEF(CONFIG_VGA_SIZE_400x300, 2, 1)),
      SCREEN_H * (MUXDEF(CONFIG_VGA_SIZE_400x300, 2, 1)),
      0, &window, &renderer);
  SDL_SetWindowTitle(window, title);
  texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
      SDL_TEXTUREACCESS_STATIC, SCREEN_W, SCREEN_H);
  SDL_RenderPresent(renderer);
}

static inline void update_screen() {
  SDL_UpdateTexture(texture, NULL, vmem, SCREEN_W * sizeof(uint32_t));
  SDL_RenderClear(renderer);
  SDL_RenderCopy(renderer, texture, NULL, NULL);
  SDL_RenderPresent(renderer);
}
#else
static void init_screen() {}

static inline void update_screen() {
  io_write(AM_GPU_FBDRAW, 0, 0, vmem, screen_width(), screen_height(), true);
}
#endif
#endif

void vga_update_screen() {
  // TODO: call `update_screen()` when the sync register is non-zero,
  // then zero out the sync register
#ifdef CONFIG_VGA_SHOW_SCREEN
  // vgactl_port_base[1] 假设为 sync 寄存器
  if (vgactl_port_base[1] != 0) {
    update_screen();           // 刷新屏幕
    vgactl_port_base[1] = 0;  // 清零同步寄存器
  }
#endif
}

void init_vga() {
  vgactl_port_base = (uint32_t *)new_space(8);
  vgactl_port_base[0] = (screen_width() << 16) | screen_height();
#ifdef CONFIG_HAS_PORT_IO
  add_pio_map ("vgactl", CONFIG_VGA_CTL_PORT, vgactl_port_base, 8, NULL);
#else
  add_mmio_map("vgactl", CONFIG_VGA_CTL_MMIO, vgactl_port_base, 8, NULL);
#endif

  vmem = new_space(screen_size());
  add_mmio_map("vmem", CONFIG_FB_ADDR, vmem, screen_size(), NULL);
  IFDEF(CONFIG_VGA_SHOW_SCREEN, init_screen());
  IFDEF(CONFIG_VGA_SHOW_SCREEN, memset(vmem, 0, screen_size()));
}