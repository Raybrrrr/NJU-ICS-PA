#include <stdint.h>
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>

int main(int argc, char *argv[], char *envp[]);
extern char **environ;
// void call_main(uintptr_t *args) {
//   uintptr_t *base = args;
//   int argc = *base;
//   base += 1;
//   char **argv = (char **)base;
//   // printf("argc:%d\n",argc);
//   // for(int i = 0; i < argc; i++) printf("argv[%d]: %s\n", i, argv[i]);
//   base += (argc + 1);
//   char **envp = (char **)base;
//   environ = envp;
//   exit(main(argc,argv,envp));
//   assert(0);
// }

void call_main(uintptr_t *args) {
  int argc = *args;
  char **argv = (char **)(args + 1);
  char **envp = (char **)(args + argc + 2);

  // 打印参数信息
  // printf("call_main: argc = %d\n", argc);
  // for (int i = 0; i < argc; i++) {
  //   printf("argv[%d] = %s\n", i, argv[i]);
  // }

  // // 打印 envp 前几个
  // for (int i = 0; envp[i] != NULL && i < 5; i++) {
  //   printf("envp[%d] = %s\n", i, envp[i]);
  // }
  char *empty[] =  {NULL };
  environ = envp;
  exit(main(argc, argv, envp));


  // int argc = (int)args[0];         // 第一个值就是 argc
  // char **argv = (char **)&args[1];// argv 指针数组紧接着 argc
  // char **envp = argv + argc + 1;  // argv 后面紧接着 envp 指针数组
  // extern char **environ;
  // environ = envp;                  // 设置全局环境变量指针

  // int ret = main(argc, argv, envp); // 调用用户 main
  // exit(ret);
  assert(0);
}
