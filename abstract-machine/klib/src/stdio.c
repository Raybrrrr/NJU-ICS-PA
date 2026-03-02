#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdarg.h>
#define __NATIVE_USE_KLIB__

extern void __am_putchar(char c);
static void itoa(int value, char *buf);
int printf(const char *fmt, ...) {
  // va_list ap;
  // va_start(ap, fmt);
  // for (; *fmt; fmt++) {
  //   if (*fmt != '%') {
  //     __am_putchar(*fmt);
  //   } else {
  //     fmt++;
  //     if (*fmt == 's') {
  //       char *s = va_arg(ap, char*);
  //       while (*s) __am_putchar(*s++);
  //     } else if (*fmt == 'd') {
  //       int val = va_arg(ap, int);
  //       char buf[32];
  //       itoa(val, buf);
  //       char *p = buf;
  //       while (*p) __am_putchar(*p++);
  //     } else {
  //       __am_putchar('%');
  //       __am_putchar(*fmt);
  //     }
  //   }
  // }
  // va_end(ap);
  // return 0;
  static char buf[1024];
  va_list ap;
  va_start(ap, fmt);
  int len = vsprintf(buf, fmt, ap);
  va_end(ap);
  for (int i = 0; i < len; i++) __am_putchar(buf[i]);
  return len;
}
// ------------- 新增两个工具函数（最小限度增加） -------------
static void utoa(unsigned int value, char *buf) {
  char tmp[32];
  int i = 0;

  if (value == 0) {
    buf[0] = '0';
    buf[1] = '\0';
    return;
  }

  while (value > 0) {
    tmp[i++] = (value % 10) + '0';
    value /= 10;
  }

  int j = 0;
  while (i--) buf[j++] = tmp[i];
  buf[j] = '\0';
}

static void xtoa(unsigned int value, char *buf, int upper) {
  char tmp[32];
  int i = 0;

  if (value == 0) {
    buf[0] = '0';
    buf[1] = '\0';
    return;
  }

  while (value > 0) {
    int d = value & 0xf;
    if (d < 10) tmp[i++] = '0' + d;
    else tmp[i++] = (upper ? 'A' : 'a') + (d - 10);
    value >>= 4;
  }

  int j = 0;
  while (i--) buf[j++] = tmp[i];
  buf[j] = '\0';
}
static void ltoa(long value, char *buf) {
  char tmp[32];
  int i = 0;
  int sign = value;

  if (value == 0) {
    buf[0] = '0';
    buf[1] = '\0';
    return;
  }

  if (value < 0) value = -value;

  while (value > 0) {
    tmp[i++] = (value % 10) + '0';
    value /= 10;
  }

  int j = 0;
  if (sign < 0) buf[j++] = '-';
  while (i--) buf[j++] = tmp[i];
  buf[j] = '\0';
}



#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

static void itoa(int value, char *buf) {
  // 把整数转成字符串
  char tmp[32];
  int i = 0, sign = value;

  if (value == 0) {
    buf[0] = '0';
    buf[1] = '\0';
    return;
  }

  if (value < 0) value = -value;

  while (value > 0) {
    tmp[i++] = (value % 10) + '0';
    value /= 10;
  }

  int j = 0;
  if (sign < 0) buf[j++] = '-';
  while (i--) buf[j++] = tmp[i];
  buf[j] = '\0';
}
// utoa 仅处理 32 位无符号整数，如果 size_t 是 64 位，需要扩展为 utoa64
static void utoa_size(size_t value, char *buf) {
  char tmp[32];
  int i = 0;

  if (value == 0) {
      buf[0] = '0';
      buf[1] = '\0';
      return;
  }

  while (value > 0) {
      tmp[i++] = (value % 10) + '0';
      value /= 10;
  }

  int j = 0;
  while (i--) buf[j++] = tmp[i];
  buf[j] = '\0';
}

// int printf(const char *fmt, ...) {
//   panic("Not implemented");
// }

// int vsprintf(char *out, const char *fmt, va_list ap) {
//   panic("Not implemented");
// }
int vsprintf(char *out, const char *fmt, va_list ap) {
  char *p = out;
  for (; *fmt; fmt++) {
    if (*fmt != '%') {
      if (p) *p++ = *fmt;
      else __am_putchar(*fmt);
      continue;
    }
    fmt++;

     //解析宽度控制
    int width = 0;
    int zero_fill = 0;
 
    if (*fmt == '0') {//%0Nd
       zero_fill = 1;
       fmt++;
    }
 
    while (*fmt >= '0' && *fmt <= '9') {
       width = width * 10 + (*fmt - '0');
       fmt++;
    }

    
    int is_long=0;
    if (*fmt=='l') { is_long=1; fmt++; }

    switch (*fmt) {

      case 'd': {
        
        if (is_long) {
          long val = va_arg(ap, long);
          char buf[32];
          ltoa(val, buf);  // 需要实现 ltoa(long, char*) 类似 itoa
          char *s = buf;
          while (*s) {
            if (p) *p++ = *s;
            else __am_putchar(*s);
            s++;
          }
        } else {
          int val = va_arg(ap, int);
          char buf[32];
          itoa(val, buf);
          char *s = buf;
          while (*s) {
            if (p) *p++ = *s;
            else __am_putchar(*s);
            s++;
          }
        }
        break;
      }
      
      // case 'd': {
      //   int val = va_arg(ap, int);
      //   char buf[32];
      //   itoa(val, buf);

      //   int len = 0;
      //   for (char *s = buf; *s; s++) len++;

      //   int pad = (width > len) ? (width - len) : 0;
      //   if (zero_fill && val < 0) {
      //     if (p) *p++ = '-';
      //     else __am_putchar('-');
      //     buf[0] = buf[1]; // remove negative sign for padding
      //     buf[1] = '\0';
      //     len--;
      //   }

      //   while (pad--) {
      //     if (p) *p++ = zero_fill ? '0' : ' ';
      //     else __am_putchar(zero_fill ? '0' : ' ');
      //   }

      //   char *s = buf;
      //   while (*s) {
      //     if (p) *p++ = *s;
      //     else __am_putchar(*s);
      //     s++;
      //   }
      //   break;
      // }

// ====== 新增：支持 %u ======
      case 'u': {
        unsigned int val = va_arg(ap, unsigned int);
        char buf[32];
        utoa(val, buf);

        int len = 0; for (char *s = buf; *s; s++) len++;
        int pad = (width > len) ? (width - len) : 0;

        while (pad--) {
          if (p) *p++ = zero_fill ? '0' : ' ';
          else __am_putchar(zero_fill ? '0' : ' ');
        }

        for (char *s = buf; *s; s++) {
          if (p) *p++ = *s;
          else __am_putchar(*s);
        }
        break;
      }

      // ====== 新增：支持 %x（小写十六进制） ======
      case 'x': {
        unsigned int val = va_arg(ap, unsigned int);
        char buf[32];
        xtoa(val, buf, 0);

        int len = 0; for (char *s = buf; *s; s++) len++;
        int pad = (width > len) ? (width - len) : 0;

        while (pad--) {
          if (p) *p++ = zero_fill ? '0' : ' ';
          else __am_putchar(zero_fill ? '0' : ' ');
        }

        for (char *s = buf; *s; s++) {
          if (p) *p++ = *s;
          else __am_putchar(*s);
        }
        break;
      }

      // ====== 新增：支持 %p（指针，等价于 0x%08x） ======
      case 'p': {
        uintptr_t val = (uintptr_t)va_arg(ap, void*);
        char buf[32];
        xtoa((unsigned int)val, buf, 0);  // nanos-lite 是 32bit

        // 输出 "0x"
        if (p) { *p++ = '0'; *p++ = 'x'; }
        else { __am_putchar('0'); __am_putchar('x'); }

        // 不对齐直接输出
        for (char *s = buf; *s; s++) {
          if (p) *p++ = *s;
          else __am_putchar(*s);
        }
        break;
      }


      case 's': {
        char *s = va_arg(ap, char *);
        while (*s) {
          if (p) *p++ = *s;
          else __am_putchar(*s);
          s++;
        }
        break;
      }

      case 'c': {
        char c = (char)va_arg(ap, int);
        if (p) *p++ = c;
        else __am_putchar(c);
        break;
      }
      
      case 'z': {
        fmt++;
        if (*fmt == 'u') {   // 处理 %zu
            size_t val = va_arg(ap, size_t);
            char buf[32];
            utoa_size(val, buf);  // 用上面的函数
            for (char *s = buf; *s; s++) {
                if (p) *p++ = *s;
                else __am_putchar(*s);
            }
        } else {
            // 未识别的格式符，原样输出
            if (p) { *p++ = '%'; *p++ = 'z'; *p++ = *fmt; }
            else { __am_putchar('%'); __am_putchar('z'); __am_putchar(*fmt); }
        }
        break;
    }
    
      case '%': {
        if (p) *p++ = '%';
        else __am_putchar('%');
        break;
      }
      default: {
        if (p) { *p++ = '%'; *p++ = *fmt; }
        else { __am_putchar('%'); __am_putchar(*fmt); }
      }
    }
  }
  if (p) *p = '\0';
  return p ? (int)(p - out) : 0;
}


int sprintf(char *out, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);

  char *p = out;
  for (; *fmt; fmt++) {
    if (*fmt != '%') {
      *p++ = *fmt;
      continue;
    }
    fmt++; //skip '%'
    if (*fmt == 'd') {
      int val = va_arg(ap, int);
      char numbuf[32];
      itoa(val, numbuf);
      for (char *s = numbuf; *s; s++) *p++ = *s;
    } 
    else if (*fmt == 's') {
      char *str = va_arg(ap, char *);
      while (*str) *p++ = *str++;
    }
    else if (*fmt == 'c') {
      char c = (char)va_arg(ap, int);
      *p++ = c;
    } 
    else {
      //未实现的格式符，原样输出
      *p++ = '%';
      *p++ = *fmt;
    }
  }

  *p = '\0';
  va_end(ap);
  return p - out; //返回写入的字符数
}
int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  char *p = out;
  size_t written = 0; // 已写入的字符数
  size_t total = 0;   // 实际需要写入的字符数（不受 n 限制）

  for (; *fmt; fmt++) {
      if (*fmt != '%') {
          total++;
          if (written + 1 < n) {
              if (p) *p++ = *fmt;
              written++;
          }
          continue;
      }

      fmt++; // skip '%'

      // 简化，只处理常见类型
      char buf[32];
      char *s = NULL;
      int width = 0;
      int zero_fill = 0;

      if (*fmt == '0') { zero_fill = 1; fmt++; }
      while (*fmt >= '0' && *fmt <= '9') { width = width * 10 + (*fmt - '0'); fmt++; }

      int is_long = 0;
      if (*fmt == 'l') { is_long = 1; fmt++; }

      switch (*fmt) {
          case 'd': {
              if (is_long) {
                  long val = va_arg(ap, long);
                  ltoa(val, buf);
              } else {
                  int val = va_arg(ap, int);
                  itoa(val, buf);
              }
              s = buf;
              break;
          }
          case 'u': {
              unsigned int val = va_arg(ap, unsigned int);
              utoa(val, buf);
              s = buf;
              break;
          }
          case 'x': {
              unsigned int val = va_arg(ap, unsigned int);
              xtoa(val, buf, 0);
              s = buf;
              break;
          }
          case 'p': {
              uintptr_t val = (uintptr_t)va_arg(ap, void*);
              xtoa((unsigned int)val, buf, 0);
              buf[0] = '0'; buf[1] = 'x';
              s = buf;
              break;
          }
          case 's': s = va_arg(ap, char*); break;
          case 'c': {
              char c = (char)va_arg(ap, int);
              total++;
              if (written + 1 < n) { *p++ = c; written++; }
              continue;
          }
          case '%': {
              total++;
              if (written + 1 < n) { *p++ = '%'; written++; }
              continue;
          }
          default: {
              total += 2;
              if (written + 2 < n) { *p++ = '%'; *p++ = *fmt; written += 2; }
              continue;
          }
      }

      // 输出 s
      if (s) {
          int len = 0;
          char *t = s;
          while (*t) { len++; t++; }
          total += len;

          // 宽度填充
          int pad = (width > len) ? (width - len) : 0;
          while (pad-- > 0) {
              if (written + 1 < n) { *p++ = zero_fill ? '0' : ' '; written++; }
          }

          while (*s) {
              if (written + 1 < n) *p++ = *s;
              s++;
              written++;
          }
      }
  }

  // 末尾保证 '\0'
  if (n > 0) {
      if (written >= n) p = out + n - 1;
      *p = '\0';
  }

  return (int)total; // 返回实际需要写入的字符数
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int ret = vsnprintf(out, n, fmt, ap);
  va_end(ap);
  return ret;
}

// int snprintf(char *out, size_t n, const char *fmt, ...) {
//   panic("Not implemented");
// }

// int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
//   panic("Not implemented");
// }
#endif
