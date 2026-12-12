/*
 * utl.h - Utility Interface
 *
 * Declares utility functions for file I/O and filename handling.
 */

#ifndef UTL_H
#define UTL_H

#include <stdbool.h>
#include <stdint.h>

long utl_load_binary(const char* fileName, uint8_t* dst, long maxSize);
int utl_save_binary(const char* fileName, uint8_t* src);
bool utl_has_file_extension(const char *fileName, const char *extension);

#endif