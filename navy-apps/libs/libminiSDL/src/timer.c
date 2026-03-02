#include <NDL.h>
#include <sdl-timer.h>
#include <stdio.h>
#include <assert.h>

SDL_TimerID SDL_AddTimer(uint32_t interval, SDL_NewTimerCallback callback, void *param) {
  assert(0);
  return NULL;
}

int SDL_RemoveTimer(SDL_TimerID id) {
  assert(0);
  return 1;
}

uint32_t SDL_GetTicks() {
      // NDL_GetTicks() 返回自系统启动以来的毫秒数
    // SDL_GetTicks 返回自程序启动以来经过的毫秒数
    static uint32_t start = 0;
    if (start == 0) {
        start = NDL_GetTicks();
    }
    return NDL_GetTicks() - start;
}

void SDL_Delay(uint32_t ms) {
  uint32_t time = NDL_GetTicks();
  while (NDL_GetTicks()-time < ms);
}
