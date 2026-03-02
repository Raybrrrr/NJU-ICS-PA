#include <fs.h>

#include "device.h"
// typedef size_t (*ReadFn) (void *buf, size_t offset, size_t len);
// typedef size_t (*WriteFn) (const void *buf, size_t offset, size_t len);

// size_t ramdisk_read(void* buf, size_t offset, size_t len);
// size_t ramdisk_write(const void* buf, size_t offset, size_t len);

// typedef struct {
//   char *name;
//   size_t size;
//   size_t disk_offset;//上面三个都不变
//   size_t open_offset; // 当前文件操作的偏移量
//   ReadFn read;
//   WriteFn write;
// } Finfo;

size_t ramdisk_size = 0;
enum {FD_STDIN, FD_STDOUT, FD_STDERR, FD_FB};
//enum {FD_STDIN, FD_STDOUT, FD_STDERR, FD_EVENT, FD_FBINFO, FD_FBDEV};
size_t invalid_read(void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

size_t invalid_write(const void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

/* This is the information about all files in disk. */
Finfo file_table[] __attribute__((used)) = {
  [FD_STDIN]  = {"stdin",          0, 0, 0, invalid_read,  invalid_write},
  [FD_STDOUT] = {"stdout",         0, 0, 0, invalid_read,  serial_write},
  [FD_STDERR] = {"stderr",         0, 0, 0, invalid_read,  serial_write},
  [FD_FB] = {"/dev/fb",            0, 0, 0, invalid_read, fb_write},

#include "files.h"
{"/dev/events", 0, 0, 0, events_read, invalid_write},
{"/proc/dispinfo", 0, 0, 0, dispinfo_read, invalid_write},

};

const int NR_FILES=sizeof(file_table)/sizeof(Finfo);


void init_fs() {
  // TODO: initialize the size of /dev/fb
  AM_GPU_CONFIG_T cfg = io_read(AM_GPU_CONFIG);

  int screen_w = cfg.width;
  int screen_h = cfg.height;

  // 每个像素 4B (32bit)
  file_table[FD_FB].size = screen_w * screen_h * sizeof(uint32_t);
  //file_table[FD_FBDEV].size = io_read(AM_GPU_CONFIG).vmemsz;
  //Optional: print file table for debug
  // for (int i = 0; i < NR_FILES; i++) {
  //   printf("file[%d] = %s, size=%d, offset=%d\n",
  //          i, file_table[i].name, file_table[i].size, file_table[i].disk_offset);
  // }
}

 
int fs_open(const char *pathname, int flags, int mode){
  for (int i = 3; i < NR_FILES; i++) {
        if (strcmp(file_table[i].name, pathname) == 0) {
          // printf("[fs_open] OPEN %s => fd=%d, size=%d, offset=%d\n",
          //   pathname, i, file_table[i].size, file_table[i].disk_offset);
            file_table[i].open_offset = 0;
            return i;
        }
    }
  panic("file %s not found", pathname);
}
 
 
int fs_close(int fd){
  return 0;
}
 
size_t fs_read(int fd, void *buf, size_t len){
  // printf("[fs_read] fd=%d name=%s read_offset=%d len=%d disk_offset=%d\n",
  //   fd,
  //   file_table[fd].name,
  //   file_table[fd].open_offset,
  //   len,
  //   file_table[fd].disk_offset);

  assert(fd >= 0 && fd <= LENGTH(file_table));
  Finfo* f = &file_table[fd];

  // stdin/stdout/stderr special handling
  if (fd == FD_STDIN) return 0;

  // Log("读操作开始[fs_read] ENTER fd=%d name=%s open_offset=%zu len=%zu disk_offset=%zu", 
  //   fd, f->name, f->open_offset, len, f->disk_offset);

  if (f->read) {
    return f->read(buf, 0, len);
  }

  size_t remain = f->size - f->open_offset;
  if (remain < len) len = remain;
  if (len <= 0) return 0;
  ramdisk_read(buf, f->disk_offset + f->open_offset, len);

  f->open_offset += len;
  
  // 打印调试信息：读操作结束
  //Log("读操作结束[fs_read] LEAVE fd=%d new_open_offset=%zu ret=%zu", fd, f->open_offset, len);

  return len;
 
}
 
size_t fs_write(int fd, const void *buf, size_t len) {
 
  assert(fd >= 0 && fd <= LENGTH(file_table));
  Finfo* f = &file_table[fd];

  // Log(" 打印调试信息：写操作开始[fs_write] ENTER fd=%d name=%s open_offset=%zu len=%zu disk_offset=%zu", 
  //   fd, f->name, f->open_offset, len, f->disk_offset);

  if (f->write) {
      return f->write(buf, f->open_offset, len);
  }

  size_t remain = f->size - f->open_offset;
  if (remain < len) len = remain;
  if (len <= 0) return 0;
  ramdisk_write(buf, f->disk_offset + f->open_offset, len);

  f->open_offset += len;

  // 打印调试信息：写操作结束
  //Log("写操作结束[fs_write] LEAVE fd=%d new_open_offset=%zu ret=%zu", fd, f->open_offset, len);

  return len;
}
 
size_t fs_lseek(int fd, size_t offset, int whence){
  if (fd <= 2) {
        Log("ignore lseek %s", file_table[fd].name);
        return -1;
  }
  // Log("[fs_lseek] ENTER fd=%d name=%s open_offset=%d offset=%d whence=%d",
  //   fd, file_table[fd].name, (int)file_table[fd].open_offset, (int)offset, whence);
  Finfo* f = &file_table[fd];
 switch (whence) {
 case SEEK_SET: f->open_offset = offset; break;
 case SEEK_CUR: f->open_offset += offset; break;
 case SEEK_END: f->open_offset = file_table[fd].size + offset; break;
 default: panic("invalid whence");
 }

 if (f->open_offset > file_table[fd].size) {
     f->open_offset = file_table[fd].size;
 }
 //Log("[fs_lseek] LEAVE fd=%d new_open_offset=%d", fd, (int)file_table[fd].open_offset);
 return f->open_offset;
}

