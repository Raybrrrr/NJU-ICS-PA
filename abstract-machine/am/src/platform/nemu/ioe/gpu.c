// #include <am.h>
// #include <nemu.h>
// #include <stdio.h>
// #define SYNC_ADDR (VGACTL_ADDR + 4)

// void __am_gpu_init() {
//   int i;
//   // 用于存储GPU配置
//   struct {
//       int width;
//       int height;
//   } cfg;

//   // 读取屏幕大小
//   ioe_read(AM_GPU_CONFIG, &cfg);
//   int w = cfg.width;
//   int h = cfg.height;

// // 2. 获取帧缓冲指针
//   uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;
//   for (i = 0; i < w * h; i ++) fb[i] = 0;
//   outl(SYNC_ADDR, 1);
// }

// void __am_gpu_config(AM_GPU_CONFIG_T *cfg) {
//   printf("[DEBUG] __am_gpu_config called\n");
//   uint32_t *vgactl = (uint32_t *)VGACTL_ADDR;
//     cfg->width  = (*vgactl) & 0xFFFF;
//     cfg->height = ((*vgactl) >> 16) & 0xFFFF;
//     cfg->present = true;
//     cfg->has_accel = false;
//     cfg->vmemsz = cfg->width * cfg->height * 4;
//   // *cfg = (AM_GPU_CONFIG_T) {
//   //   .present = true, .has_accel = false,
//   //   .width = 400,    // VGA 模拟分辨率宽度
//   //   .height = 300,   // VGA 模拟分辨率高度
//   //   .vmemsz = 400*300*4   // 每个像素 4 字节
//   };

// #define VRAM_ADDR 0xa1000000

// void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl) {
//   uint32_t *fb = (uint32_t *)VRAM_ADDR;
//   uint32_t *vgactl = (uint32_t *)VGACTL_ADDR;
//   int width  = (*vgactl) & 0xFFFF;
//   int height = ((*vgactl) >> 16) & 0xFFFF;

//   uint32_t *pixels = (uint32_t *)ctl->pixels;  // cast

//   for (int j = 0; j < ctl->h; j++) {
//     for (int i = 0; i < ctl->w; i++) {
//         int x = ctl->x + i;
//         int y = ctl->y + j;
//         if (x >= 0 && x < width && y >= 0 && y < height) {
//             fb[y * width + x] = pixels[j * ctl->w + i];
//         }
//     }
// }

//   if (ctl->sync) {
//       *vgactl = (*vgactl) | 0x1;  // bit0置1表示立即刷新
//   }

//   // printf("[DEBUG] __am_gpu_fbdraw called, x=%d y=%d w=%d h=%d sync=%d\n",
//   //   ctl->x, ctl->y, ctl->w, ctl->h, ctl->sync);
//   //   if (ctl->sync) {
//   //     printf("[DEBUG] screen sync requested\n");
//   // }
//   // if (ctl->sync) {
//   //   outl(SYNC_ADDR, 1);
//   // }
// }

//gpu.c
#include <am.h>
#include <nemu.h>

#define SYNC_ADDR (VGACTL_ADDR + 4)

void __am_gpu_init() {
  // int i;
  // AM_GPU_CONFIG_T cfg;
  // ioe_read(AM_GPU_CONFIG, &cfg);
  // int w = cfg.width;
  // int h = cfg.height;
  // uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;
  // for (i = 0; i < w * h; i ++) fb[i] = 0;
  // outl(SYNC_ADDR, 1);
}

void __am_gpu_config(AM_GPU_CONFIG_T *cfg) {
  uint32_t val = inl(VGACTL_ADDR);
  uint32_t screen_width = val >> 16;
  uint32_t screen_height = val & 0xffff;

  *cfg = (AM_GPU_CONFIG_T) {
    .present = true, .has_accel = false,
    .width = screen_width, .height = screen_height,
    .vmemsz = screen_height * screen_width * sizeof(uint32_t)
  };
}

void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl) {
  uint32_t *fb = (uint32_t*)(uintptr_t)FB_ADDR;
  uint32_t screen_width = inl(VGACTL_ADDR) >> 16;
  uint32_t *pixels = (uint32_t *)(uintptr_t)ctl->pixels;
  
  for (int row = 0; row < ctl->h; row++) {
    for (int col = 0; col < ctl->w; col++) {
      int dst_index = (ctl->y + row) * screen_width + (ctl->x + col);
      int src_index = row * ctl->w + col;
      fb[dst_index] = pixels[src_index];
    }
  }

  if (ctl->sync) {
    outl(SYNC_ADDR, 1);
  }
}

void __am_gpu_status(AM_GPU_STATUS_T *status) {
  status->ready = true;
}