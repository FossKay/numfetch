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

size_t line;
uint8_t model;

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

void clear_line() {
  eadk_display_push_rect_uniform((eadk_rect_t){0, 18*line, WIDTH, 18}, (eadk_color_t)BG);
}

void draw_content(char *title, size_t title_length, char *buffer) {
  eadk_display_draw_string(title,  char_xy(0,            line), 1, BLUE,  BG);
  eadk_display_draw_string(buffer, char_xy(title_length, line), 1, WHITE, BG);
  line++;
}

void draw_uptime() {
  // unsigned long long time_val = (unsigned long long)(eadk_timing_millis());
  uint64_t time_val = eadk_timing_millis();

#define SEC 1000
#define MIN 60000
#define HOUR 3600000
#define DAY 86400000

  char buffer[BUFFER];
  // sprintf(buffer, "%llums", time_val);
  if(time_val < SEC) {
    sprintf(buffer, "%" PRIu64 "ms", time_val);
  } else if(time_val < MIN) {
    sprintf(buffer, "%" PRIu64 "s", time_val/SEC);
  } else if(time_val < HOUR) {
    sprintf(buffer, "%" PRIu64 "min %" PRIu64 "s",
        time_val/MIN, (time_val/SEC)%60);
  } else if(time_val < DAY) {
    sprintf(buffer, "%" PRIu64 "h %" PRIu64 "min %" PRIu64 "s",
        time_val/HOUR, (time_val/MIN)%60, (time_val/SEC)%60);
  } else {
    sprintf(buffer, "%" PRIu64 "d %" PRIu64 "h %" PRIu64 "min",
        time_val/DAY, (time_val/HOUR)%24, (time_val/MIN)%60);
  }

  draw_content("Uptime: ", 8, buffer);
}

void draw_model() {
  // 0 is unknown, 1 is N0110/N0115, 2 is N0120
  char buffer[BUFFER];
  if(model==0) {
    sprintf(buffer, "simulator");
  } else if(model == 1) {
    sprintf(buffer, "N0110 / N0115");
  } else {
    sprintf(buffer, "N0120");
  }

  draw_content("Host: ", 6, buffer);
}

void draw_storage() {
  char buffer[BUFFER];

  if(model) {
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
    sprintf(buffer, "unknown");
  }

  draw_content("Disk: ", 6, buffer);
}

void draw_brightness() {
  uint32_t brightness = (100 * (uint32_t)eadk_backlight_brightness()) / 240;
  char buffer[BUFFER];
  sprintf(buffer, "%" PRIu32 "%%", brightness);

  draw_content("Brightness: ", 12, buffer);
}

uint8_t get_battery_level() {
#if PLATFORM_DEVICE
  SVC_RETURNING_SINGLE_REGISTER(SVC_BATTERY_LEVEL, uint8_t, "svc %[immediate] ; mov %[returnValue], r0")
#endif
#if !PLATFORM_DEVICE
  return eadk_battery_level();
#endif
}

_Bool is_charging() {
#if PLATFORM_DEVICE
  SVC_RETURNING_SINGLE_REGISTER(SVC_BATTERY_IS_CHARGING, _Bool, "svc %[immediate] ; mov %[returnValue], r0")
#endif
#if !PLATFORM_DEVICE
  return eadk_battery_is_charging();
#endif
}

void draw_battery() {
  // https://github.com/Naereen/A-JavaScript-interpreter-for-the-NumWorks-calculator/blob/main/src/javascript/espruino_embedded.c
  uint8_t battery = get_battery_level();
  // float voltage;
  // __asm__ volatile("svc %[immediate] ; mov %[voltage], r0" : [voltage] "=r"(voltage) : [immediate] "I"(5) : "r0", "r1", "r2", "r3");
  _Bool charging = is_charging();

  char buffer[BUFFER];
  char charge[BUFFER];

  if(battery == 5) {
    sprintf(charge, "Full");
  } else if(charging) {
    sprintf(charge, "Charging");
  } else {
    sprintf(charge, "Discharging");
  }

  sprintf(buffer, "%" PRIu8 "%% [%s]", battery * 20, charge);

  draw_content("Battery: ", 9, buffer);
}

void draw_os() {
  char buffer[BUFFER];
  char os[BUFFER];
  char arch[BUFFER];
  
  if(model) {
    sprintf(buffer, "Epsilon aarch32 ARMv7");
  } else {
    sprintf(os, "unknown");
#ifdef __APPLE__
    sprintf(os, "MacOS");
#endif
#ifdef _WIN32
    sprintf(os, "Windows");
#endif
#ifdef __linux__
    sprintf(os, "Linux");
#endif

    sprintf(arch, "unknown");
#ifdef __x86_64__
    sprintf(arch, "x86_64");
#endif
#ifdef __aarch64__
    sprintf(arch, "aarch64");
#endif

    sprintf(buffer, "%s %s", os, arch);
  }
  
  draw_content("OS: ", 4, buffer);
}

void draw_info() {
  if(model) {
    // TODO: get the actual N0110/N0115 specs
    draw_content("MCU: ", 5, "STM32F730");
    draw_content("CPU: ", 5, "ARM Cortex M7 @ 216 MHz");
    draw_content("Memory: ", 8, "256KB");
  } else {
    draw_content("MCU: ", 5, "uknnown");
    draw_content("CPU: ", 5, "unknown");
    draw_content("Memory: ", 8, "unknown");
  }
}

void draw_display() {
  if(model) {
    draw_content("Display: ", 9, "320x240 in 2.8\", 40Hz");
  } else {
    draw_content("Display: ", 9, "320x240");
  }
}

/*
Specs (N0120):
OS: Epsilon aarch32 ARMv7
MCU: STM32F730 (https://www.numworks.com/engineering/hardware/electrical/schematics/)
CPU: ARM Cortex M7 @ 216 MHz (https://www.numworks.com/engineering/specs/)
Display: 320x240 in 2.8", 40Hz
Memory: 256KB
*/

void draw_screen() {
  line = 0;
  eadk_display_push_rect_uniform((eadk_rect_t){0, 0, WIDTH, HEIGHT}, BG);
  draw_os();
  draw_model();
  draw_uptime();
  draw_display();
  draw_brightness();
  draw_info();
  draw_storage();
  draw_battery();
}

int main(int argc, char *argv[]) {
  model = extapp_calculator_model();
  eadk_display_wait_for_vblank(); // no tearing on 1st frame
  draw_screen();
  while(1) {
    eadk_display_wait_for_vblank(); // no tearing
    line = 2;
    clear_line();
    draw_uptime();
    line = 9;
    clear_line();
    draw_battery();
    if (eadk_keyboard_key_down(eadk_keyboard_scan(), eadk_key_back)) {
      return 1;
    }
  }
}
