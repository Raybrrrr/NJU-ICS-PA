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

#include "sdb.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>



#define NR_WP 32

typedef struct watchpoint {
  int NO;
  struct watchpoint *next;

  char expr[128];         //监视的表达式字符串
  uint32_t old_val;       //表达式上次求值结果

} WP;

static WP wp_pool[NR_WP] = {};//池
static WP *head = NULL, *free_ = NULL;
//组织使用中的监视点结构;组织空闲的监视点结构

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
  }

  head = NULL;
  free_ = wp_pool;
}
WP* new_wp() {
  if (free_ == NULL) {
    printf("No free watchpoints available!\n");
    assert(0);
  }

  WP *wp = free_;
  free_ = free_->next; //从空闲链表取出
  wp->next = head;     //插入使用链表头
  head = wp;
  return wp;
}

void free_wp(WP *wp) {
  // 从 head 中删除 wp
  if (head == wp) {
    head = head->next;
  } else {
    WP *prev = head;
    while (prev && prev->next != wp) prev = prev->next;
    if (prev) prev->next = wp->next;
  }

  //加回free_链表头
  wp->next = free_;
  free_ = wp;
}

/* TODO: Implement the functionality of watchpoint */

//依赖 expr() 函数来计算表达式的值 
extern word_t expr(char *e, bool *success);

/* 创建并设置一个监视点（表达式字符串由 caller 提供） */
WP* wp_create_with_expr(const char *expr_str) {
  if (expr_str == NULL) return NULL;

  /* 先尝试计算一次表达式以验证合法性并获得初值 */
  char tmp[512];
  strncpy(tmp, expr_str, sizeof(tmp)-1);
  tmp[sizeof(tmp)-1] = '\0';
  bool ok = false;
  word_t val = expr(tmp, &ok);
  if (!ok) {
    printf("Set watchpoint failed: invalid expression: %s\n", expr_str);
    return NULL;
  }

  WP *wp = new_wp();
  /* 复制表达式字符串到 wp */
  strncpy(wp->expr, expr_str, sizeof(wp->expr)-1);
  wp->expr[sizeof(wp->expr)-1] = '\0';
  wp->old_val = (uint32_t)val;

  printf("Set watchpoint %d: %s = %u (0x%x)\n", wp->NO, wp->expr, wp->old_val, wp->old_val);
  return wp;
}

/*删除编号为 no 的监视点（如果存在*/
void wp_delete_by_no(int no) {
  WP *wp = head;
  while (wp) {
    if (wp->NO == no) {
      free_wp(wp);
      printf("Watchpoint %d deleted.\n", no);
      return;
    }
    wp = wp->next;
  }
  printf("No watchpoint with number %d\n", no);
}

/*列出当前所有使用中的监视点*/
void wp_display_all(void) {
  printf("Num\tExpr\t\tValue\n");
  if (head == NULL) {
    printf("No watchpoints.\n");
    return;
  }
  WP *wp = head;
  while (wp) {
    printf("%d\t%s\t\t%u (0x%x)\n", wp->NO, wp->expr, wp->old_val, wp->old_val);
    wp = wp->next;
  }
}

/* 在每条指令后调用：检查所有监视点的当前值，
若发现与上次值不同，打印信息并设置触发标记true，只记录并打印。
 */
bool wp_check_all_and_update(void) {
  bool any_triggered = false;
  WP *wp = head;
  while (wp) {
    bool ok = false;
    char tmp[512];
    strncpy(tmp, wp->expr, sizeof(tmp)-1);
    tmp[sizeof(tmp)-1] = '\0';
    word_t new_val = expr(tmp, &ok);
    if (!ok) {
      /*如果表达式在运行时变得非法（例如引用了不存在的寄存器），跳过它*/
      wp = wp->next;
      continue;
    }

    if ((uint32_t)new_val != wp->old_val) {
      printf("\nWatchpoint %d triggered!\n", wp->NO);
      printf("  Expr: %s\n", wp->expr);
      printf("  Old value = %u (0x%x)\n", wp->old_val, wp->old_val);
      printf("  New value = %u (0x%x)\n", (uint32_t)new_val, (uint32_t)new_val);
      wp->old_val = (uint32_t)new_val;
      any_triggered = true;
      /* 不返回立即停止，以便打印可能同时触发的其它监视点。
         trace_and_difftest() 负责设置 nemu_state.state = NEMU_STOP; */
    }
    wp = wp->next;
  }
  return any_triggered;
}