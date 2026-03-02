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
#include "expr.h"
#include <isa.h>
#include <memory/vaddr.h>
/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>
#include <stdlib.h>  // atoi
#include <assert.h>  // assert
#include <string.h>
#include <stdio.h>
enum {
  TK_NOTYPE = 256, TK_EQ,
  TK_NUM,
  TK_HEX,
  TK_REG,
  TK_DEREF,
  TK_NEQ,   // 新增 不等于
  TK_AND,   // 新增 逻辑与
  /* TODO: Add more token types */

};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {

  /* TODO: Add more rules.
   * Pay attention to the precedence level of different rules.
   */

  {" +", TK_NOTYPE},    // 一个或多个spaces
  {"\\+", '+'},         // plus
  {"0[xX][0-9a-fA-F]+", TK_HEX},  // 十六进制数
  {"[0-9]+", TK_NUM},            // 十进制整数
  {"\\-", '-'},                  // 减
  {"\\*", '*'},                  // 乘
  {"/", '/'},                    // 除
  {"\\(", '('},                  // 左括号
  {"\\)", ')'},                  // 右括号
  {"\\$[a-zA-Z0-9]+", TK_REG},   // 寄存器
  {"!=", TK_NEQ},                // 不等于
  {"&&", TK_AND},               // 逻辑与
  {"==", TK_EQ},        // equal
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}


#define MAX_TOKEN 655360   //确保能容纳表达式
static Token tokens[MAX_TOKEN] __attribute__((used)) = {};
static int nr_token __attribute__((used)) = 0;

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        //Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
         //   i, rules[i].regex, position, substr_len, substr_len, substr_start);

        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

        switch (rules[i].token_type) {
          case TK_NOTYPE:
            break;
          case TK_NUM:
          case TK_HEX:
          case TK_REG:
          case '+': case '-': case '*': case '/':
          case '(': case ')':
            int len = substr_len;
            if (len >= 32){
              len = 31;
            } 
            tokens[nr_token].type = rules[i].token_type;
            strncpy(tokens[nr_token].str, substr_start, len);
            tokens[nr_token].str[len] = '\0';      // 末尾加 '\0'
            nr_token++;
            break;
          default:
            tokens[nr_token].type = rules[i].token_type;
            int len2 = substr_len;
            if (len2 >= 32){
              len2 = 31;
            } 
            strncpy(tokens[nr_token].str, substr_start, len2);
            tokens[nr_token].str[len2] = '\0';      // 末尾加 '\0'
            nr_token++;
            break;
        }
        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}
static word_t eval(int p, int q, bool *success);
void reset_tokens() {
  nr_token = 0;
}


word_t expr(char *e, bool *success) {
  // cpu.gpr[10] = 123; // a0临时调试
  // cpu.gpr[11] = 456; // a1
  // cpu.gpr[5]  = 789; // t0
  // cpu.gpr[28] = 321; // t3
  // vaddr_write(0x80000000, 4, 0x00150513);

  if (!make_token(e)) {
    *success = false;
    return 0;
  }
  for (int i = 0; i < nr_token; i++) {
    if (tokens[i].type == '*') {
        if (i == 0 || tokens[i-1].type == '+' || tokens[i-1].type == '-' ||
            tokens[i-1].type == '*' || tokens[i-1].type == '/' ||
            tokens[i-1].type == '(' || tokens[i-1].type == TK_EQ ||
            tokens[i-1].type == TK_NEQ || tokens[i-1].type == TK_AND ||
            tokens[i-1].type == TK_DEREF) {  // 注意加上 TK_DEREF
            tokens[i].type = TK_DEREF;
        }
    }
}

  /* TODO: Insert codes to evaluate the expression. */
  return eval(0, nr_token - 1, success);
}


//检查tokens是不是被一对匹配的括号完全包围
static bool check_parentheses(int p, int q) {
  if (tokens[p].type != '(' || tokens[q].type != ')') return false;

  int count = 0;
  for (int i = p; i <= q; i++) {
    if (tokens[i].type == '(') count++;
    else if (tokens[i].type == ')') count--;
    if (count == 0 && i < q) return false; //合法但not match的括号
  }
  return count == 0;
}

// 判断tokens[i]是否是单目负号
//-出现在表达式开头或紧跟在(或其他运算符+-*/后面，则它是负号,否则就是减号
static bool is_unary_minus(int i) {
  if (tokens[i].type != '-') return false;
  if (i == 0) return true; //开头
  int prev_type = tokens[i - 1].type;
  if (prev_type == '(' || prev_type == '+' || prev_type == '-' ||
      prev_type == '*' || prev_type == '/') return true;
  return false;
}//

//找主运算符
static int find_main_op(int p, int q) {
  int op = -1;
  int min_priority = 100;
  int count = 0; //括号计数

  for (int i = p; i <= q; i++) {
    if (tokens[i].type == '(') count++;
    else if (tokens[i].type == ')') count--;
    if (count > 0) continue; //括号内不考虑主运算

    int priority = -1;
    switch (tokens[i].type) {
      case TK_AND: priority = 0; break;      // 最低优先级
      case TK_EQ: case TK_NEQ: priority = 0; break;
      case '+': priority = 1; break;
      case '-': 
        if (is_unary_minus(i)) continue; //负号不当主运算符
        priority = 1; 
        break;
      case '*': case '/': priority = 2; break;
      default: continue;
    }

    if (priority <= min_priority) {//取最右边最低优先级运算符
      min_priority = priority;
      op = i;
    }
  }
  return op;
}

static word_t eval(int p, int q, bool *success) {
  if (p > q) {
    *success = false;
    return 0;
  }
  else if (p == q) { //单个token
    if (tokens[p].type == TK_NUM) {
      *success = true;
      return (word_t)atoi(tokens[p].str);
  }
  else if (tokens[p].type == TK_HEX) {
      *success = true;
      return (word_t)strtoul(tokens[p].str, NULL, 16);
  }
  else if (tokens[p].type == TK_REG) {
      word_t val = isa_reg_str2val(tokens[p].str + 1, success);//跳过$
      return val;
  }
  else {
      *success = false;
      return 0;
  }
  }
  else if (check_parentheses(p, q)) {
    return eval(p + 1, q - 1, success);
  }
   // 单目负号
  else if (is_unary_minus(p)) {
    word_t val = eval(p + 1, q, success);
    if (!*success) return 0;
    return (word_t)(-(int32_t)val);  //强制转换为有符号，再取负,不然算不了-1+2
  }
  else if (tokens[p].type == TK_DEREF) {//指针解引用
    word_t addr = eval(p + 1, q, success);
    if (!*success) return 0;
    #if defined(__riscv64) || defined(RISCV64)
        return vaddr_read(addr, 8); // 64位
    #else
        return vaddr_read(addr, 4); // 32位
    #endif
}
  else {
    // 未被外层括号包围 不知道是非法还是合法，先检查括号，如果不配对直接报错
    int balance = 0;
    for (int i = p; i <= q; i++) {
        if (tokens[i].type == '(') balance++;
        else if (tokens[i].type == ')') balance--;
        if (balance < 0) {
            *success = false;
            return 0; //非法表达式
        }
    }
    if (balance != 0) {
        *success = false;
        return 0; //非法表达式
    }
    
    int op = find_main_op(p, q);
    if (op == -1) { //找不到主运算符
      *success = false;
      return 0;
    }
    uint64_t val1 = eval(p, op - 1, success);
    if (!*success) return 0;
    uint64_t val2 = eval(op + 1, q, success);
    if (!*success) return 0;

    switch (tokens[op].type) {
      case '+': return (word_t)(val1 + val2);
      case '-': return (word_t)(val1 - val2);
      case '*': return (word_t)(val1 * val2);
      case '/': 
        if (val2 == 0) { *success = false; return 0; }
        return (word_t)(val1 / val2);
      case TK_EQ: return val1 == val2;
      case TK_NEQ: return val1 != val2;
      case TK_AND: return val1 && val2;
      default: assert(0);
    }
  }
  *success = false;
  return 0;
}
