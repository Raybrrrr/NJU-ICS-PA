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

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include <string.h>
#include <stdbool.h>//

// this should be enough
static char buf[65536] = {};//存放随机生成的表达式字符串
static char code_buf[65536 + 128] = {}; // a little larger than `buf`
static char *code_format =
"#include <stdio.h>\n"
"int main() { "
"  unsigned result = %s; "
"  printf(\"%%u\", result); "
"  return 0; "
"}";

static uint32_t choose(uint32_t n) {
  return rand() % n;
}
// 添加一个标志，避免数字直接跟括号
static bool last_was_num = false;

static void gen_num() {
  uint32_t num = rand();
  char tmp[16];
  sprintf(tmp, "%u", num);//把数字转换成字符串
  if (strlen(buf) + strlen(tmp)+1 < sizeof(buf)) {
    // 如果前面是数字或右括号，先加一个-
    if (last_was_num) strcat(buf, "-");
    strcat(buf, tmp);
    last_was_num = true;
  }
}

static void gen_rand_op() {//随机生成一个运算符并
  char ops[] = "+-*/";//追加到缓冲区，并保证字符串结尾
  char op = ops[choose(4)];
  size_t len = strlen(buf);
  if (len + 1 < sizeof(buf)) {
      buf[len] = op;
      buf[len+1] = '\0';
      last_was_num = false;
  }
}

static void maybe_add_space() {
  if (choose(3) == 0) {//1/3概率插入空格
      size_t len = strlen(buf);
      if (len + 1 < sizeof(buf)) {
          buf[len] = ' ';
          buf[len+1] = '\0';
      }
  }
}

#define MAX_DEPTH 3

void gen_rand_expr(int depth) {
    if (strlen(buf) >= sizeof(buf) - 16) return;
    if (depth > MAX_DEPTH) { maybe_add_space(); gen_num(); maybe_add_space(); return; }

    int choice = choose(3);
    switch(choice) {
        case 0:
            maybe_add_space(); gen_num(); maybe_add_space();
            break;
        case 1:
            maybe_add_space();
            if (strlen(buf) + 2 < sizeof(buf)) {
                if (last_was_num) strcat(buf, "-");
                strcat(buf, "(");
            }
            last_was_num = false;
            gen_rand_expr(depth + 1);
            maybe_add_space();
            if (strlen(buf) + 1 < sizeof(buf)) strcat(buf, ")");
            last_was_num = false; //括号结尾不要认为是数字
            maybe_add_space();
            break;
        case 2:
            gen_rand_expr(depth + 1);
            maybe_add_space();
            gen_rand_op();
            maybe_add_space();
            if (strlen(buf) > 0 && buf[strlen(buf)-1] == '/') {
                maybe_add_space();
                uint32_t num = 1 + rand() % 1000; //避免除0
                char tmp[16];
                sprintf(tmp, "%u", num);
                if (strlen(buf) + strlen(tmp) < sizeof(buf)) strcat(buf, tmp);
            } else {
                gen_rand_expr(depth + 1);
            }
            maybe_add_space();
            break;
    }
}



int main(int argc, char *argv[]) {
  int seed = time(0);
  srand(seed);
  int loop = 1;
  if (argc > 1) {
    sscanf(argv[1], "%d", &loop);
  }
  int i;
  for (i = 0; i < loop; i ++) {
    buf[0] = '\0';//清buf
    last_was_num = false;
    gen_rand_expr(0);  

    sprintf(code_buf, code_format, buf);

    FILE *fp = fopen("/tmp/.code.c", "w");
    assert(fp != NULL);
    fputs(code_buf, fp);
    fclose(fp);
//-w屏蔽warning
    int ret = system("gcc -w /tmp/.code.c -o /tmp/.expr");
    if (ret != 0) continue;

    fp = popen("/tmp/.expr", "r");
    assert(fp != NULL);

    int result;
    ret = fscanf(fp, "%d", &result);
    pclose(fp);

    printf("%u %s\n", result, buf);
  }
  return 0;
}
