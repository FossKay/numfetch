#include "eadk.h"

#define WIDTH 320
#define HEIGHT 240
//#define FPS 20

uint64_t start;
uint64_t time_val;
//size_t frame_index;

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

void draw_screen() {
  // access data.rle with eadk_external_data[byte_index]
#define BUFFER 1000
  char timestamp[BUFFER];
  timestamp[BUFFER-1] = 0; // end of string
  char* idx = timestamp + BUFFER-1;
  eadk_display_push_rect_uniform((eadk_rect_t){0, 0, WIDTH, HEIGHT}, 0xFFFF);
  while(time_val != 0) {
    idx--;
    *idx = '0' + time_val%10;
    time_val /= 10;
  }
  // shows uptime in ms
  eadk_display_draw_string(idx, (eadk_point_t){0, 0}, 1, 0x0000, 0xFFFF);
}

int main(int argc, char *argv[]) {
  eadk_display_wait_for_vblank(); // no tearing on 1st frame
  start = eadk_timing_millis();
  time_val = start;
  //frame_index = 0;

  while(1) {
    if (eadk_keyboard_key_down(eadk_keyboard_scan(), eadk_key_back)) {
      return 1;
    }

    // draw till next frame
    draw_screen();

    /*
    frame_index++;
    uint64_t target_time = (1000 * frame_index)/FPS;
    uint64_t current_time = (eadk_timing_millis() - start);

    if (current_time < target_time) {
      eadk_timing_msleep(target_time - current_time);
      eadk_display_wait_for_vblank(); // reduce tearing
    }
    */

    eadk_display_wait_for_vblank(); // reduce tearing
    time_val = eadk_timing_millis();
  }
}
