#include <NDL.h>
#include <SDL.h>
#include <assert.h>
#include <string.h>
#include <stdio.h> // for printf

#define keyname(k) #k,
#define keynum(k) #k

#define NUM_KEYS 256
static uint8_t keystat[NUM_KEYS];


static const char *keyname[] = {
  "NONE",
  _KEYS(keyname)
};

int SDL_PushEvent(SDL_Event *ev) {
  assert(0);
  return 0;
}


int SDL_PollEvent(SDL_Event *ev) {
  char ndl_buf[64];
  int succ;
  succ = NDL_PollEvent(ndl_buf, sizeof(ndl_buf));
  //printf("[SDL_PollEvent] NDL_PollEvent returned: %d, buf: '%s'\n", succ, ndl_buf);
  if (succ != 0) {
    char keystr[64], keydown;
    sscanf(ndl_buf, "k%c %s", &keydown, keystr);
    if (strcmp(keystr, "NONE") == 0) return 0; // 忽略 NONE
    //printf("[SDL_PollEvent] Parsed key: %s, type: %c\n", keystr, keydown);
    ev->type = keydown=='d' ? SDL_KEYDOWN : SDL_KEYUP;

    for (int i=0; i<NUM_KEYS; i++) {
      if (strcmp(keystr, keyname[i]) == 0) {
        ev->key.keysym.sym = i;
        keystat[i] = keydown=='d' ? 1 : 0;
        //printf("[SDL_PollEvent] Key index: %d, keystat: %d\n", i, keystat[i]);
        break;
      }
    }
    return 1;
  }
  else {
    ev->key.keysym.sym = 0; 
  return 0;
  }
}

int SDL_WaitEvent(SDL_Event *event) {
  while (1) {
    if (SDL_PollEvent(event)) {
      return 1; // 有事件直接返回
    }

    // 无事件时也返回，让主循环刷新动画
    event->type = 0;

    // 短延迟，避免占用 CPU
    for (volatile int i = 0; i < 1000; i++);
  }
}

// int SDL_WaitEvent(SDL_Event *event) {
//   while(1) {
//     char ndl_buf[64];
//     if (NDL_PollEvent(ndl_buf, sizeof(ndl_buf))) {
//       char keystr[64], keydown;

//       sscanf(ndl_buf, "k%c %s", &keydown, keystr);

//       event->type = keydown=='d' ? SDL_KEYDOWN : SDL_KEYUP;

//       for (int i=0; i<NUM_KEYS; i++) {
//         if (strcmp(keystr, keyname[i]) == 0) {
//           event->key.keysym.sym = i;
//           keystat[i] = keydown=='d' ? 1 : 0;
//           break;
//         }
//       }


//       return 1;
//     }
//   }

//   return 0;
// }

int SDL_PeepEvents(SDL_Event *ev, int numevents, int action, uint32_t mask) {
  assert(0);
  return 0;
}

uint8_t* SDL_GetKeyState(int *numkeys) {

  char ndl_buf[64];
  int succ;
  succ = NDL_PollEvent(ndl_buf, sizeof(ndl_buf));
  if (succ != 0) {
    char keystr[64], keydown;
    sscanf(ndl_buf, "k%c %s", &keydown, keystr);
    for (int i=0; i<NUM_KEYS; i++) {
      if (strcmp(keystr, keyname[i]) == 0) {
        keystat[i] = keydown=='d' ? 1 : 0;
        break;
      }
    }
  }
  if (numkeys) *numkeys = NUM_KEYS;
  return keystat;
}