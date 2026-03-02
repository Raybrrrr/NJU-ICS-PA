#include <stdio.h>
#include <assert.h>
#include "syscall.h"  // 这里确保 _lseek 声明可用

int main() {
  FILE *fp = fopen("/share/files/num", "r+");
  assert(fp);
  setvbuf(stdout, NULL, _IONBF, 0);  // 关闭 stdout 缓冲
  //printf("在5000之前[DEBUG] fseek to offset %d\n", 500 * 5);
  fseek(fp, 0, SEEK_END);
  long size = ftell(fp);
  
  assert(size == 5000);
  //printf("在这之前[DEBUG] fseek to offset %d\n", 500 * 5);
  fseek(fp, 500 * 5, SEEK_SET);
  //printf("[DEBUG] fseek to offset %d\n", 500 * 5);
  int i, n;
  for (i = 500; i < 1000; i ++) {
    fscanf(fp, "%d", &n);
    assert(n == i + 1);
  }

  fseek(fp, 0, SEEK_SET);
  
 // printf("[DEBUG] fseek to offset 0 for writing\n");
  for (i = 0; i < 500; i ++) {
    fprintf(fp, "%4d\n", i + 1 + 1000);
  }
  //printf("[DEBUG] Finished writing first 500 numbers\n");

  for (i = 500; i < 1000; i ++) {
    fscanf(fp, "%d", &n);
    assert(n == i + 1);
  }

  fseek(fp, 0, SEEK_SET);
  //printf("[DEBUG] fseek to offset 0 for final check\n");
  for (i = 0; i < 500; i ++) {
    fscanf(fp, "%d", &n);
    assert(n == i + 1 + 1000);
  }

  fclose(fp);

  printf("PASS!!!\n");

  return 0;
}
