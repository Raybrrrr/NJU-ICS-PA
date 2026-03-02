#include <klib.h>
#include <klib-macros.h>
#include <stdint.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

size_t strlen(const char *s) {
  const char *p = s;
  while (*p) p++;
  return (size_t)(p - s);
}

char *strcpy(char *dst, const char *src) {
  char *d = dst;
  while ((*d++ = *src++) != '\0') { /* copy including '\0' */ }
  return dst;
}

char *strncpy(char *dst, const char *src, size_t n) {
  char *d = dst;
  size_t i = 0;
  while (i < n && *src) {
    *d++ = *src++;
    i++;
  }
  while (i < n) { /* pad with 0 */
    *d++ = '\0';
    i++;
  }
  return dst;
}

/* strcat: 将 src 拼接到 dst（假定 dst 有足够空间），返回 dst */
char *strcat(char *dst, const char *src) {
  char *d = dst;
  while (*d) d++;           /* 到达 dst 末尾 */
  while ((*d++ = *src++) != '\0') { }
  return dst;
}

/* strcmp: 字典序比较，返回 <0, 0, >0 */
int strcmp(const char *s1, const char *s2) {
  while (*s1 && (*s1 == *s2)) {
    s1++; s2++;
  }
  return (int)(unsigned char)(*s1) - (int)(unsigned char)(*s2);
}

/* strncmp: 最多比较 n 个字符 */
int strncmp(const char *s1, const char *s2, size_t n) {
  size_t i = 0;
  if (n == 0) return 0;
  while (i < n - 1 && *s1 && (*s1 == *s2)) {
    s1++; s2++; i++;
  }
  return (int)(unsigned char)(*s1) - (int)(unsigned char)(*s2);
}

/* memset: 将 s 的前 n 个字节设置为 (unsigned char)c，返回 s */
void *memset(void *s, int c, size_t n) {
  unsigned char *p = (unsigned char *)s;
  unsigned char v = (unsigned char)c;
  while (n--) {
    *p++ = v;
  }
  return s;
}

/* memmove: 处理重叠的内存拷贝，返回 dst */
void *memmove(void *dst, const void *src, size_t n) {
  unsigned char *d = (unsigned char *)dst;
  const unsigned char *s = (const unsigned char *)src;
  if (d == s || n == 0) return dst;
  if (d < s) {
    /* 向前拷贝 */
    while (n--) {
      *d++ = *s++;
    }
  } else {
    /* 向后拷贝，防止覆盖源数据 */
    d += n;
    s += n;
    while (n--) {
      *--d = *--s;
    }
  }
  return dst;
}

/* memcpy: 标准允许对重叠未定义；为稳妥起见用 memmove 实现 */
void *memcpy(void *out, const void *in, size_t n) {
  return memmove(out, in, n);
}

/* memcmp: 比较前 n 字节，返回 <0,0,>0 */
int memcmp(const void *s1, const void *s2, size_t n) {
  const unsigned char *a = (const unsigned char *)s1;
  const unsigned char *b = (const unsigned char *)s2;
  while (n--) {
    if (*a != *b) return (int)(*a) - (int)(*b);
    a++; b++;
  }
  return 0;
}
#endif
