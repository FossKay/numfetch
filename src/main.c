#include "eadk.h"
#include "storage.h"
#include "svcall.h"

#include <stdint.h>
#include <stdio.h>
#include <inttypes.h>

#define WIDTH 320
#define HEIGHT 240
#define BUFFER 1000

// https://rgbcolorpicker.com/565
// Alacritty BTW
#define BG 0x18c3
#define BLUE 0x75b5
#define WHITE 0xd6ba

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

void draw_uptime() {
  // unsigned long long time_val = (unsigned long long)(eadk_timing_millis());
  uint64_t time_val = eadk_timing_millis();

  char buffer[BUFFER];
  // sprintf(buffer, "%llums", time_val);
  sprintf(buffer, "%" PRIu64 "ms", time_val);

  // shows uptime in ms
  char uptime[] = "Uptime: ";
  eadk_display_draw_string(uptime, char_xy(0,                0), 1, BLUE,  BG);
  eadk_display_draw_string(buffer, char_xy(sizeof(uptime)-1, 0), 1, WHITE, BG);
}

void draw_model() {
  // 0 is unknown, 1 is N0110/N0115, 2 is N0120
  uint8_t model = extapp_calculatorModel();
  char buffer[BUFFER];
  if(model==0) {
    sprintf(buffer, "simulator");
  } else if(model == 1) {
    sprintf(buffer, "N0110 / N0115");
  } else {
    sprintf(buffer, "N0120");
  }

  char storage[] = "Model: ";
  eadk_display_draw_string(storage, char_xy(0,                 1), 1, BLUE,  BG);
  eadk_display_draw_string(buffer,  char_xy(sizeof(storage)-1, 1), 1, WHITE, BG);
}

void draw_storage() {
  char buffer[BUFFER];

  if(extapp_calculatorModel()) {
    // actually disabled my calculator's screen and activated exam mode?!
    // the compiler warns you about so many things when compiling storage.c
    // and it's actually randomly broken sometimes
    uint32_t used = extapp_used();
    uint32_t storage_size = extapp_size();
    uint32_t free_space = storage_size - used;

    uint32_t percentage = used * 100 / storage_size;
    //sprintf(buffer, "Works");
    sprintf(buffer, "%" PRIu32 ".%" PRIu32 "KB / %" PRIu32 ".%" PRIu32 "KB (%" PRIu32 "%%)",
        used/1000, (used/100)%10, storage_size/1000, (storage_size/100)%10, percentage);
  } else {
    sprintf(buffer, "SKIPPED");
  }

  char storage[] = "Storage: ";
  eadk_display_draw_string(storage, char_xy(0,                 2), 1, BLUE,  BG);
  eadk_display_draw_string(buffer,  char_xy(sizeof(storage)-1, 2), 1, WHITE, BG);
 
  // 0 is unknown, 1 is N0110/N0115, 2 is N0120
  uint8_t model = extapp_calculatorModel();
}

void draw_brightness() {
  uint32_t brightness = (100 * (uint32_t)eadk_backlight_brightness()) / 240;
  char buffer[BUFFER];
  sprintf(buffer, "%" PRIu32 "%%", brightness);

  char bright[] = "Brightness: ";
  eadk_display_draw_string(bright, char_xy(0,                3), 1, BLUE,  BG);
  eadk_display_draw_string(buffer, char_xy(sizeof(bright)-1, 3), 1, WHITE, BG);
}

void draw_battery() {
  // https://github.com/Naereen/A-JavaScript-interpreter-for-the-NumWorks-calculator/blob/main/src/javascript/espruino_embedded.c
  uint8_t battery;
  __asm__ volatile("svc %[immediate] ; mov %[battery], r0" : [battery] "=r"(battery) : [immediate] "I"(4) : "r0", "r1", "r2", "r3"); // seems to work

  // float voltage;
  // __asm__ volatile("svc %[immediate] ; mov %[voltage], r0" : [voltage] "=r"(voltage) : [immediate] "I"(5) : "r0", "r1", "r2", "r3");

  char buffer[BUFFER];
  sprintf(buffer, "%" PRIu8 "%%", battery * 20);

  char batt[] = "Battery: ";
  eadk_display_draw_string(batt,   char_xy(0,              4), 1, BLUE,  BG);
  eadk_display_draw_string(buffer, char_xy(sizeof(batt)-1, 4), 1, WHITE, BG);
}

/*
Specs (N0120):
OS: Epsilon (ARMv7)
MCU: STM32F730 (https://www.numworks.com/engineering/hardware/electrical/schematics/)
CPU: ARM Cortex M7 @ 216 MHz (https://www.numworks.com/engineering/specs/)
Screen: 320x240 @ 40Hz
RAM: 256KB
*/

void draw_screen() {
  eadk_display_push_rect_uniform((eadk_rect_t){0, 0, WIDTH, HEIGHT}, BG);
  draw_uptime();
  draw_model();
  draw_storage();
  draw_brightness();
  draw_battery();
}

int main(int argc, char *argv[]) {
  eadk_display_wait_for_vblank(); // no tearing on 1st frame
  //frame_index = 0;

  // draw till next frame
  draw_screen();

  while(1) {
    if (eadk_keyboard_key_down(eadk_keyboard_scan(), eadk_key_back)) {
      return 1;
    }
  }
}
