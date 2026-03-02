#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include <common.h>

typedef struct watchpoint {
  int NO;
  struct watchpoint *next;
  char expr[128];
  uint32_t old_val;
} WP;

void init_wp_pool(void);
WP* new_wp(void);
void free_wp(WP *wp);
WP* wp_create_with_expr(const char *expr);
void wp_delete_by_no(int no);
void wp_display_all(void);
bool wp_check_all_and_update(void);

#endif
