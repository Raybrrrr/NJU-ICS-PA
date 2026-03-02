#include <am.h>
#include <nemu.h>
//#include <klib.h>


#define KEYDOWN_MASK 0x8000

// void __am_input_keybrd(AM_INPUT_KEYBRD_T *kbd) {
//   kbd->keydown = false;
//   kbd->keycode = AM_KEY_NONE;
//   ioe_read(AM_INPUT_KEYBRD, kbd);
  
// }

void __am_input_keybrd(AM_INPUT_KEYBRD_T *kbd) {
  uint32_t keyinfo = inl(KBD_ADDR);

  kbd->keydown = (keyinfo & KEYDOWN_MASK) != 0;
  kbd->keycode = keyinfo & ~KEYDOWN_MASK;
  //ioe_read(AM_INPUT_KEYBRD, kbd);这个函数本身也是在调用am_input_keybrd函数，所以死循环了
}