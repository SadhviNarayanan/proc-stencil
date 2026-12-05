#ifndef __STRING_H__
#define __STRING_H__

#include <stddef.h> // size_t, NULL (freestanding header, no libc needed)

#define MAX_STRING_LEN 256

/*
 * Merged from proc-stencil, mm-stencil and fs_maker.
 */

// string stuff
size_t strlen(const char *str);
char *strncpy(char *dest, const char *src, size_t len);
char *strncat(char *dest, const char *src, size_t n);
int strncmp(const char *s1, const char *s2, size_t n);
char *strstr(const char *haystack, const char *needle);

// memory stuff
void *memset(void *p, int byte, size_t size);
void *memcpy(void *dest, const void *src, size_t n);

#endif // __STRING_H__
