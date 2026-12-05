#include "string.h"

/*
 * NOTE: compile this file with -fno-tree-loop-distribute-patterns (or
 * -fno-builtin). At -O2 and above, GCC can turn the loops in memset/memcpy
 * into calls to memset/memcpy -- which are these functions -- giving infinite
 * recursion. At -O0/-Og this cannot happen, but the flag keeps it safe.
 */

/*
 * See "man 3 strlen"
 */
size_t strlen(const char *str) {
    // count characters up to, but not including, the terminator
    size_t len = 0;
    while (str[len] != '\0') {
        len++;
    }
    return len;
}

/*
 * See "man 3 strncpy"
 *
 * Copies at most len characters, stops at src's terminator, and pads the rest
 * of dest with '\0'. Like libc, dest is NOT terminated if src has len or more
 * characters.
 */
char *strncpy(char *dest, const char *src, size_t len) {
    size_t i = 0;
    for (; i < len && src[i] != '\0'; i++) {
        dest[i] = src[i];
    }
    for (; i < len; i++) {
        dest[i] = '\0';
    }
    return dest;
}

/*
 * See "man 3 strncat"
 */
char *strncat(char *dest, const char *src, size_t n) {
    // append starting at dest's terminator -- overwriting it
    size_t start = strlen(dest);
    size_t i = 0;
    while (i < n && src[i] != '\0') {
        dest[start + i] = src[i];
        i++;
    }
    dest[start + i] = '\0';
    return dest;
}

/*
 * See "man 3 strncmp"
 */
int strncmp(const char *s1, const char *s2, size_t n) {
    // stop at the first difference, or when either string ends
    for (size_t i = 0; i < n; i++) {
        if (s1[i] != s2[i] || s1[i] == '\0') {
            // cast to unsigned char so the sign is defined
            return (unsigned char) s1[i] - (unsigned char) s2[i];
        }
    }
    // the first n characters are identical
    return 0;
}

/*
 * See "man 3 strstr"
 */
char *strstr(const char *haystack, const char *needle) {
    if (*needle == '\0') {
        return (char *) haystack;
    }

    // try to match the needle starting at each position in the haystack
    for (size_t i = 0; haystack[i] != '\0'; i++) {
        size_t j = 0;
        while (needle[j] != '\0' && haystack[i + j] == needle[j]) {
            j++;
        }
        // hit the end of the needle, so every character matched
        if (needle[j] == '\0') {
            return (char *) haystack + i;
        }
    }
    return NULL;
}

/*
 * See "man 3 memset"
 */
void *memset(void *p, int byte, size_t size) {
    unsigned char *bytes = (unsigned char *) p;
    for (size_t i = 0; i < size; i++) {
        bytes[i] = (unsigned char) byte;
    }
    return p;
}

/*
 * See "man 3 memcpy"
 */
void *memcpy(void *dest, const void *src, size_t n) {
    unsigned char *d = (unsigned char *) dest;
    const unsigned char *s = (const unsigned char *) src;
    for (size_t i = 0; i < n; i++) {
        d[i] = s[i];
    }
    return dest;
}