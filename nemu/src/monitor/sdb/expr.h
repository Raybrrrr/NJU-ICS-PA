//需要在nemu的main里用expr但sdb里没有.h文件，于是自己写一个最小的，提供接口
#ifndef __EXPR_H__
#define __EXPR_H__
#include <common.h> 
#include <stdbool.h>
typedef struct token {
    int type;
    char str[32];
  } Token;

void reset_tokens();
// 解析表达式 e，返回计算结果
// success 为输出参数，如果解析失败则置为 false
word_t expr(char *e, bool *success);

#endif // __EXPR_H__
