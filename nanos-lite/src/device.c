#include "device.h"
#include <common.h>

#if defined(MULTIPROGRAM) && !defined(TIME_SHARING)
# define MULTIPROGRAM_YIELD() yield()
#else
# define MULTIPROGRAM_YIELD()
#endif

#define NAME(key) \
  [AM_KEY_##key] = #key,

static const char *keyname[256] __attribute__((used)) = {
  [AM_KEY_NONE] = "NONE",
  AM_KEYS(NAME)
};

size_t serial_write(const void *buf, size_t offset, size_t len) {
  yield(); 
  for (int i=0; i<len; i++) { putch(*((char*)buf + i)); }
  return len;
}
size_t events_read(void *buf, size_t offset, size_t len) {
  yield(); 
  AM_INPUT_KEYBRD_T t = io_read(AM_INPUT_KEYBRD);
  return snprintf((char *)buf, len, "%s %s\n", 
    t.keydown ? "kd" : "ku",
    keyname[t.keycode]);
}
// size_t events_read(void *buf, size_t offset, size_t len) {
//   size_t ret;
//   AM_INPUT_KEYBRD_T ev = io_read(AM_INPUT_KEYBRD);
//   if (ev.keycode == AM_KEY_NONE) return 0;

//   ret = snprintf(buf, len, "k%c %s\n", ev.keydown ? 'd' : 'u', keyname[ev.keycode]);
//   return ret;
// }

size_t dispinfo_read(void *buf, size_t offset, size_t len) {
  AM_GPU_CONFIG_T gpuconfig = io_read(AM_GPU_CONFIG);
  return snprintf(buf, len, "WIDTH : %d\nHEIGHT : %d\n", gpuconfig.width, gpuconfig.height);
}

// size_t fb_write(const void *buf, size_t offset, size_t len) {
//  AM_GPU_CONFIG_T ev = io_read(AM_GPU_CONFIG);
//   int width = ev.width;
 
//   offset /= 4;
//   len /= 4;
 
//   int y = offset / width;
//   int x = offset - y * width;
 
//   io_write(AM_GPU_FBDRAW, x, y, (void *)buf, len, 1, true);
 
//   return len;
// }

size_t fb_write(const void *buf, size_t offset, size_t len) {
  yield(); 
  AM_GPU_CONFIG_T cfg = io_read(AM_GPU_CONFIG);
  int W = cfg.width;

  int pixel_offset = offset / 4;
  int x = pixel_offset % W;
  int y = pixel_offset / W;

  int w = len / 4;
  io_write(AM_GPU_FBDRAW, x, y, (void *)buf, w, 1, true);
  return len;
}


void init_device() {
  Log("Initializing devices...");
  ioe_init();
}
