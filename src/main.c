#include "eadk.h"
#include <inttypes.h>
#include <stdio.h>

#define WIDTH 320
#define HEIGHT 240
#define FPS 20

uint64_t start;
size_t frame_index;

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
  char timestamp[100];
  eadk_display_push_rect_uniform((eadk_rect_t){WIDTH, HEIGHT}, 0xFFFF);
  sprintf(timestamp, "%" PRIu64, eadk_timing_millis());
  eadk_display_draw_string(timestamp, (eadk_point_t){0, 0}, 0, 0x0000, 0xFFFF);
}

int main(int argc, char *argv[]) {
  start = eadk_timing_millis();
  frame_index = 0;
  eadk_display_wait_for_vblank(); // no tearing on 1st frame

  while(1) {
    if (eadk_keyboard_key_down(eadk_keyboard_scan(), eadk_key_back)) {
      return 1;
    }

    // draw till next frame
    draw_screen();
    // handle progress bar
    frame_index++;

    uint64_t target_time = (1000 * frame_index)/FPS;
    uint64_t current_time = (eadk_timing_millis() - start);

    if (current_time < target_time) {
      eadk_timing_msleep(target_time - current_time);
      eadk_display_wait_for_vblank(); // reduce tearing
    }
  }
}
