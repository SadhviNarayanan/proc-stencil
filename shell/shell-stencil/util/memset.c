#include "memset.h"

#include <stddef.h> // for size_t

void *memset(void *s, int c, size_t n) {
    // void * cannot be indexed; write through a byte pointer
    unsigned char *bytes = (unsigned char *) s;
    for (size_t i = 0; i < n; i++) {
        bytes[i] = (unsigned char) c;
    }

    return s;
}
