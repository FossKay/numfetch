#include "eadk.h"

#define WIDTH 320
#define HEIGHT 240

// https://rgbcolorpicker.com/565
// Alacritty BTW
#define BG 0x18c3
#define BLUE 0x75b5
#define WHITE 0xd6ba

uint64_t start;
uint64_t time_val;

const char eadk_app_name[]
#if PLATFORM_DEVICE
    __attribute__((section(".rodata.eadk_app_name")))
#endif
    = "Sample app";

const uint32_t eadk_api_level
#if PLATFORM_DEVICE
    __attribute__((section(".rodata.eadk_api_level")))
#endif
    = 0;

eadk_point_t char_xy(size_t x, size_t y) {
  // small font: 7x14
  // big font: 10x18
  return (eadk_point_t){x * 10, y * 18};
}

#define BUFFER 1000
void draw_uptime() {
  time_val = start;
  char timestamp[BUFFER];
  timestamp[BUFFER-1] = 0; // end of string
  timestamp[BUFFER-2] = 's';
  timestamp[BUFFER-3] = 'm';
  char* idx = timestamp + BUFFER-3;
  while(time_val != 0) {
    idx--;
    *idx = '0' + time_val%10;
    time_val /= 10;
  }
  // shows uptime in ms
  char uptime[] = "Uptime: ";
  eadk_display_draw_string(uptime, char_xy(0, 0),                1, BLUE,  BG);
  eadk_display_draw_string(idx,    char_xy(sizeof(uptime)-1, 0), 1, WHITE, BG);
}

void draw_screen() {
  eadk_display_push_rect_uniform((eadk_rect_t){0, 0, WIDTH, HEIGHT}, BG);
  draw_uptime();
}

int main(int argc, char *argv[]) {
  eadk_display_wait_for_vblank(); // no tearing on 1st frame
  start = eadk_timing_millis();
  //frame_index = 0;

  // draw till next frame
  draw_screen();

  while(1) {
    if (eadk_keyboard_key_down(eadk_keyboard_scan(), eadk_key_back)) {
      return 1;
    }
  }
}
