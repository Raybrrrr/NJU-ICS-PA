#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>   
#include <unistd.h>
#include <sys/time.h>
#include <assert.h>
 
// static int evtdev = -1;
// static int fbdev = -1;
static int evtdev = 3;
static int fbinfo = 4;
static int fbdev = 5;
// static int screen_w = 0, screen_h = 0;
// static int canvas_w = 0, canvas_h = 0;
static uint32_t *fb;
static int fb_fd = -1;
//屏幕大小
static int screen_w = 0, screen_h = 0;
//画布大小
static int canvas_w = 0, canvas_h = 0;
//相对于屏幕左上角的画布位置坐标
static int canvas_x = 0, canvas_y = 0;

uint32_t NDL_GetTicks() {
  struct timeval tv;
  assert(gettimeofday(&tv, NULL) == 0);
  return tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

// int NDL_PollEvent(char *buf, int len) {
//   int fd = open("/dev/events", 0, 0);
//   int ret = read(fd, buf, len);
//   assert(close(fd) == 0);
//   return ret == 0 ? 0 : 1;
// }
static int fd = -1;
int NDL_PollEvent(char *buf, int len) {
  if (fd < 0) fd = open("/dev/events", 0, 0);  // 打开一次
  int ret = read(fd, buf, len);
  return ret; // 返回实际读到的字节数
}


void NDL_OpenCanvas(int *w, int *h) {
  // char readbuf[32];
  // read(fbinfo, readbuf, strlen(readbuf));
  // sscanf(readbuf, "WIDTH : %d\nHEIGHT : %d\n", &screen_w, &screen_h);
  // fb = malloc(sizeof(uint32_t[screen_w][screen_h]));
  // for (int i=0; i<screen_w*screen_h; i++) {
  //   fb[i] = 0;
  // }

  // if (*w>screen_w || *w==0) { *w = screen_w; }
  // if (*h>screen_h || *h==0) { *h = screen_h; }
  // canvas_w = *w; canvas_h = *h;
  

  if (getenv("NWM_APP")) {
    int fbctl = 4;
    fbdev = 5;
    screen_w = *w; screen_h = *h;
    char buf[64];
    int len = sprintf(buf, "%d %d", screen_w, screen_h);
    // let NWM resize the window and create the frame buffer
    write(fbctl, buf, len);
    while (1) {
      // 3 = evtdev
      int nread = read(3, buf, sizeof(buf) - 1);
      if (nread <= 0) continue;
      buf[nread] = '\0';
      if (strcmp(buf, "mmap ok") == 0) break;
    }
    close(fbctl);
  }

  int buf_size = 1024; 
  char * buf = (char *)malloc(buf_size * sizeof(char));
  int fd = open("/proc/dispinfo", 0, 0);
  int ret = read(fd, buf, buf_size);
  assert(ret < buf_size); // to be cautious...
  assert(close(fd) == 0);
 
  int i = 0;
  int width = 0, height = 0;
//使用 strncmp 函数检查字符串 "WIDTH" 是否位于 buf 中 i 处开始的位置，以确保文件内容的格式正确。
  assert(strncmp(buf + i, "WIDTH", 5) == 0);
  //这一行将 i 增加 5，以跳过字符串 "WIDTH"。
  i += 5;
  for (; i < buf_size; ++i) {
      if (buf[i] == ':') { i++; break; }
      assert(buf[i] == ' ');
  }
  for (; i < buf_size; ++i) {
    //检查当前字符是否是数字字符。如果是，它跳出循环以开始解析宽度值。
      if (buf[i] >= '0' && buf[i] <= '9') break;
      assert(buf[i] == ' ');
  }
  for (; i < buf_size; ++i) {
    
      if (buf[i] >= '0' && buf[i] <= '9') {
        //检查当前字符是否是数字字符。如果是，它将当前字符的数字值添加到 width 变量中。
          width = width * 10 + buf[i] - '0';
      } else {
          break;
      }
  }
  assert(buf[i++] == '\n');
 
  assert(strncmp(buf + i, "HEIGHT", 6) == 0);
  i += 6;
  for (; i < buf_size; ++i) {
      if (buf[i] == ':') { i++; break; }
      assert(buf[i] == ' ');
  }
  for (; i < buf_size; ++i) {
      if (buf[i] >= '0' && buf[i] <= '9') break;
      assert(buf[i] == ' ');
  }
  for (; i < buf_size; ++i) {
      if (buf[i] >= '0' && buf[i] <= '9') {
          height = height * 10 + buf[i] - '0';
      } else {
          break;
      }
  }
 
  free(buf);
 
  screen_w = width;
  screen_h = height;
if (*w == 0 && *h == 0) {
    *w = screen_w;
    *h = screen_h;
  }
  canvas_w = *w;
  canvas_h = *h;
  canvas_x=(screen_w - canvas_w) / 2;
  canvas_y=(screen_h - canvas_h) / 2;

}

void NDL_DrawRect(uint32_t *pixels, int x, int y, int w, int h) {
 // 如果所有参数为 0，更新整个屏幕
  if (x == 0 && y == 0 && w == 0 && h == 0) {
        w = screen_w;
        h = screen_h;
        x = 0;
        y = 0;
    }
  for (int row = 0; row < h; row++) {
    int fb_y = y + canvas_y + row;
    int fb_x = x + canvas_x;

    int offset = (fb_y * screen_w + fb_x) * 4;
    lseek(fb_fd, offset, SEEK_SET);

    write(fb_fd, pixels + row * w, w * 4);
  }
}

// void NDL_DrawRect(uint32_t *pixels, int x, int y, int w, int h) {
//   // 向画布`(x, y)`坐标处绘制`w*h`的矩形图像, 并将该绘制区域同步到屏幕上
//  // 图像像素按行优先方式存储在`pixels`中, 每个像素用32位整数以`00RRGGBB`的方式描述颜色
//   for (int i = 0; i < h && y + i < canvas_h; ++i) {
//     size_t offset = ((y + canvas_y + i) * screen_w + (x + canvas_x)) * 4;
//     lseek(fb_fd, offset, SEEK_SET);
//     write(fb_fd, pixels + i * w, 4 * w);
//   }
// }
  // if (h==1) {
  //   uint32_t off = (y + (screen_h-canvas_h)/2) * screen_w + x + (screen_w-canvas_w)/2;
  //   for (int i=0; i<w; i++) {
  //     fb[off+i] = pixels[i];
  //   }
  //   printf("x=%d, y=%d, w=%d, h=%d, cw=%d, ch=%d\n", x, y, w, h, canvas_w, canvas_h);
  //   if (y == canvas_h-1) {
  //     lseek(fbdev, 0, SEEK_SET);
  //     write(fbdev, fb, screen_w*screen_h);
  //     close(fbdev);
  //   }
  //   return;
  // }
  
  // for (uint32_t j=0; j<h; j++) {
  //   uint32_t off = (y + j + (screen_h-canvas_h)/2) * screen_w + x + (screen_w-canvas_w)/2;
  //   for (int i=0; i<w; i++) {
  //     fb[off+i] = pixels[j*w+i];
  //   }
  // }
  // lseek(fbdev, 0, SEEK_SET);
  // write(fbdev, fb, screen_w*screen_h);
  // close(fbdev);
  

void NDL_OpenAudio(int freq, int channels, int samples) {
}

void NDL_CloseAudio() {
}

int NDL_PlayAudio(void *buf, int len) {
  return 0;
}

int NDL_QueryAudio() {
  return 0;
}


int NDL_Init(uint32_t flags) {
  if (getenv("NWM_APP")) {
    evtdev = 3;
  }
  fb_fd = open("/dev/fb", 0, 0);
  return 0;
}

void NDL_Quit() {
  if (fb_fd >= 0) close(fb_fd);
  exit(0);
}
