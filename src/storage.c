// Code from https://framagit.org/Yaya.Cout/numworks-extapp-storage
// Simplified & commented by @FossKay
#include <stdbool.h>
#include "storage.h"
#include <stdint.h>
#include <string.h>

// Taken from https://codereview.stackexchange.com/questions/151049/endianness-conversion-in-c/151070#151070
// (STATIC inline or else it won't compile)
static inline uint32_t reverse32(uint32_t value) {
  return (((value & 0x000000FF) << 24) |
          ((value & 0x0000FF00) <<  8) |
          ((value & 0x00FF0000) >>  8) |
          ((value & 0xFF000000) >> 24));
}

// This function takes extension for compatibility reasons, but ignores it
int extapp_file_list(const char **filename, int max_record) {
  // points to the beginning of the ram region assigned for storage
  uint32_t storage_address = extapp_address();
  char *offset = (char *)storage_address;
  const char *end_address = storage_address + (char *)extapp_size();

  if (!extapp_is_valid((const uint32_t *)offset)) {
    // storage is invalid
    return -1;
  }

  // *offset = reverse32(0xBADD0BEE) magic
  offset += 4;
  int current_record = 0;

  // keep it under the max size of the filename buffer
  // do not overflow the ram region assigned for storage
  while ((current_record < max_record) && offset < end_address) {
    // record: | size (uint16_t) | null-terminated filename | content |
    uint16_t size = *(uint16_t *)offset;
    if (size == 0) {
      break;
    }

    // skip the size
    char *name = offset + 2;
    
    filename[current_record] = name;
    current_record++;

    // point to the next record
    offset += size;
  }

  return current_record;
}

int extapp_file_list_with_extension(const char **filename, int max_record, const char * extension_to_match) {
  // points to the beginning of the ram region assigned for storage
  uint32_t storage_address = extapp_address();
  char *offset = (char *)storage_address;
  const char *end_address = storage_address + (char *)extapp_size();

  if (!extapp_is_valid((const uint32_t *)offset)) {
    // storage is invalid
    return -1;
  }

  // *offset = reverse32(0xBADD0BEE) magic
  offset += 4;
  int current_record = 0;

  // keep it under the max size of the filename buffer
  // do not overflow the ram region assigned for storage
  while ((current_record < max_record) && offset < end_address) {
    // record: | size (uint16_t) | null-terminated filename | content |
    uint16_t size = *(uint16_t *)offset;
    if (size == 0) {
      break;
    }

    // skip the size
    char *name = offset + 2;
    // find the last "dot" character and point to the string following it
    char *extension = strrchr(name, '.') + 1;

    // found the good extension
    if (strcmp(extension, extension_to_match) == 0) {
      filename[current_record] = name;
      current_record++;
    }

    // point to the next record
    offset += size;
  }

  return current_record;
}

bool extapp_file_exists(const char *filename) {
  // points to the beginning of the ram region assigned for storage
  uint32_t storage_address = extapp_address();
  char *offset = (char *)storage_address;
  const char * end_address = storage_address + (char *)extapp_size();

  if (!extapp_is_valid((const uint32_t *)offset)) {
    // storage is invalid
    return false;
  }

  // *offset = reverse32(0xBADD0BEE) magic
  offset += 4;

  // do not overflow the ram region assigned for storage
  while (offset < end_address) {
    uint16_t size = *(uint16_t *)offset;
    if (size == 0) {
      break;
    }

    // 2 bytes for the size
    char *name = offset + 2;
    // found the file
    if (strcmp(name, filename) == 0) {
      // file was found
      return true;
    }

    // jump to the next record
    offset += size;
  }

  return false;
}

const char *extapp_file_read(const char *filename, size_t *len) {
  // points to the beginning of the ram region assigned for storage
  uint32_t storage_address = extapp_address();
  char *offset = (char *)storage_address;
  const char * end_address = storage_address + (char *)extapp_size();

  if (!extapp_is_valid((const uint32_t *)offset)) {
    // storage is invalid
    return NULL;
  }

  // *offset = reverse32(0xBADD0BEE) magic
  offset += 4;

  // do not overflow the ram region assigned for storage
  while (offset < end_address) {
    uint16_t size = *(uint16_t *)offset;
    if (size == 0) {
      break;
    }

    // 2 bytes for the size
    char *name = offset + 2;
    // found file
    if (strcmp(name, filename) == 0) {
      // filename + \0
      uint16_t filename_size = strlen(name) + 1;
      // the size we got earlier is the size of the whole record
      // we want only the size of the actual content
      *len = size - 2 - filename_size;
      // point to the file content
      return offset + 2 + filename_size;
    }

    offset += size;
  }

  // file not found
  return NULL;
}

bool extapp_file_write(const char *filename, const char *content, size_t len) {
  // check if we have enough free space
  const uint32_t *record_start = extapp_next_free();
  if (record_start == NULL) {
    // the storage is invalid
    return false;
  }

  // we calculate the record end pointer: 2 bytes for size, filename length (+\0) and content length
  const uint32_t *record_end = (uint32_t *)((char *)record_start + 2 + strlen(filename) + 1 + len);
  const uint32_t *storage_end = (uint32_t *)(extapp_address() + extapp_size());

  // we would overflow storage
  if (storage_end < record_end) {
    return false;
  }

  char *writable_record_start = (char *)extapp_next_free();
  // we can write to it
  // <size> (2) | <filename> (+ \0) | <content>
  const uint16_t totalSize = 2 + strlen(filename) + 1 + len;
  // write the record size at its beginning
  *(uint16_t *)writable_record_start = totalSize;

  // write filename (with \0 at the end)
  memcpy(writable_record_start + 2, filename, strlen(filename) + 1);
  // write content
  memcpy(writable_record_start + 2 + strlen(filename) + 1, content, len);
  // overwrite the rest of the storage with zeroes
  memset(writable_record_start + 2 + strlen(filename) + 1 + len, 0,
      (char *)(extapp_address() + extapp_size()) - (writable_record_start + 2 + strlen(filename) + 1 + len));

  return true;
}

bool extapp_file_erase(const char * filename) {
  // points to the beginning of the ram region assigned for storage
  uint32_t storage_address = extapp_address();
  char *offset = (char *)storage_address;
  const char * end_address = storage_address + (char *)extapp_size();

  if (!extapp_is_valid((const uint32_t *)offset)) {
    // storage is invalid
    return false;
  }

  // *offset = reverse32(0xBADD0BEE) magic
  offset += 4;

  // Locate the record address
  char *record_address = NULL;
  while (offset < end_address) {
    // get the size of the record
    uint16_t size = *(uint16_t *)offset;
    if (size == 0) {
      break;
    }

    // get the filename
    char *name = offset + 2;

    // found the file
    if (strcmp(name, filename) == 0) {
      record_address = offset;
      break;
    }

    // jump to the next record
    offset += size;
  }

  // file not found
  if (record_address == NULL) {
    return false;
  }

  // get the file size
  const uint16_t len =  *(uint16_t *)offset;
  // move the rest of the data
  char *next_free = (char *)extapp_next_free();
  // | record 1 | record 2 (target) | record 3 | record 4
  // | record 1 | record 3 | record 4 (shifted to the left)
  memmove(offset, offset + len, next_free - (offset + len));
  // overwrite the rest of the storage with zeroes
  memset(next_free - len, 0, len);

  return true;
}

uint32_t extapp_address() {
  // https://nwagyu.org/reference/firmware/addresses-structures.html#userland-header
  return *(uint32_t *)((extapp_userland_address()) + 0xC);
}

const uint32_t extapp_size() {
  // https://nwagyu.org/reference/firmware/addresses-structures.html#userland-header
  return *(uint32_t *)((extapp_userland_address()) + 0x10);
}

const uint32_t * extapp_next_free() {
  // points to the beginning of the ram region assigned for storage
  uint32_t storage_address = extapp_address();
  char *offset = (char *)storage_address;
  const char * end_address = storage_address + (char *)extapp_size();

  if (!extapp_is_valid((const uint32_t *)offset)) {
    // storage is invalid
    return NULL;
  }

  // *offset = reverse32(0xBADD0BEE) magic
  offset += 4;

  while (offset < end_address) {
    uint16_t size = *(uint16_t *)offset;
    if (size == 0) {
      // here, we are at the place where new records should start
      return (const uint32_t *)offset;
    }

    offset += size;
  }

  // if we exited the loop, it mean that we have gone out of the storage
  return (uint32_t *)end_address;
}

const uint32_t extapp_used() {
  return (uint32_t)extapp_next_free() - extapp_address();
}

bool extapp_is_valid(const uint32_t * address) {
  return *address == reverse32(0xBADD0BEE);
}

const uint8_t extapp_calculator_model() {
  // https://nwagyu.org/reference/firmware/addresses-structures.html#slot-info
  // https://github.com/numworks/epsilon/blob/18.2.2/ion/src/device/shared/drivers/config/board.h
  // constexpr static uint32_t SRAMAddress = 0x20000000;
  // constexpr static uint32_t SRAMLength = 0x40000; // 256kB
  
#define N0110_N0115_RAM 0x20000000
#define N0120_RAM       0x24000000
#define RAM_LENGTH      0x40000

  char stack;
  uint32_t stack_ptr = (uint32_t)&stack;

  if (stack_ptr >= N0110_N0115_RAM && stack_ptr < N0110_N0115_RAM+RAM_LENGTH) {
    return 1; // N0110/N0115
  } else if (stack_ptr >= N0120_RAM && stack_ptr < N0120_RAM+RAM_LENGTH) {
    return 2; // N0120
  }

  // probably simulator
  return 0;
}

const uint32_t extapp_userland_address() {
  // Get the model
  const uint8_t model = extapp_calculator_model();
  // https://nwagyu.org/reference/firmware/addresses-structures.html#slot-info
  uint32_t *slot_info;
  
  if (model == 1) {
    slot_info = (uint32_t*)0x20000000;
  } else if (model == 2) {
    slot_info = (uint32_t*)0x24000000;
  } else {
    // simulator probably
    return 0; // NULL
  }

  return *(slot_info + 2);
}
