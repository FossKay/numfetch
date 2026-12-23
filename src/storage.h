// Code from https://framagit.org/Yaya.Cout/numworks-extapp-storage
#ifndef STORAGE_H
#define STORAGE_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

int extapp_file_list(const char **filename, int max_record);
int extapp_file_list_with_extension(const char **filename, int max_record, const char *extension);
bool extapp_file_exists(const char *filename);
const char * extapp_file_read(const char *filename, size_t *len);
bool extapp_file_write(const char *filename, const char *content, size_t len);
bool extapp_file_erase(const char *filename);
const uint32_t extapp_size();
uint32_t extapp_address();
const uint32_t extapp_used();
const uint32_t * extapp_next_free();
bool extapp_is_valid(const uint32_t *address);
// Return the calculator model : 0 is unknown, 1 is N0110/N0115, 2 is N0120
const uint8_t extapp_calculator_model();
const uint32_t extapp_userland_address();

#endif
