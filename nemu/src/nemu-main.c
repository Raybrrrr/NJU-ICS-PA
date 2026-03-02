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

#include <common.h>
#include <stdio.h>
#include <stdbool.h>
#include "monitor/sdb/expr.h"
#include "utils/mtrace.h"

#include <stdlib.h>
#include <string.h>
#include <stdint.h>

void init_monitor(int, char *[]);
void am_init_monitor();
void engine_start();
int is_exit_status_bad();

#define MAX_EXPR_LEN 65536

int main(int argc, char *argv[]) {
  /* Initialize the monitor. */
#ifdef CONFIG_TARGET_AM
  am_init_monitor();
#else
  init_monitor(argc, argv);
#endif

#ifdef CONFIG_MTRACE
    // 设置要追踪的内存区间，比如 0x80000000 - 0x8000FFFF
    mtrace_init(0x80000000, 0x8000FFFF, true);
#endif

// 打开生成的测试用例文件
// unsigned expected_result;
// char expr_str[MAX_EXPR_LEN];
// int total = 0, passed = 0, failed = 0;
// FILE *fp = fopen("input", "r");
//   if (fp != NULL) {
//     while (fscanf(fp, "%u %[^\n]", &expected_result, expr_str) == 2) {
//           total++;
//           reset_tokens();  // 清空 tokens
//           bool success = false;
//           unsigned result = expr(expr_str, &success);
//           if (success && result == expected_result) {
//               passed++;
//           } else {
//               failed++;
//           }
//       }
//       fclose(fp);
//       printf("Total: %d, Passed: %d, Failed: %d\n", total, passed, failed);
//   } else {
//       printf("No input file found. Skipping expression tests.\n");
//   }
  /* Start engine. */
  engine_start();

  return is_exit_status_bad();
}
