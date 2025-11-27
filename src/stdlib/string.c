#include <stdint.h>
#include <stddef.h>
#include "header/stdlib/string.h"

void* memset(void *s, int c, size_t n) {
    uint8_t *buf = (uint8_t*) s;
    for (size_t i = 0; i < n; i++)
        buf[i] = (uint8_t) c;
    return s;
}

void* memcpy(void* restrict dest, const void* restrict src, size_t n) {
    uint8_t *dstbuf       = (uint8_t*) dest;
    const uint8_t *srcbuf = (const uint8_t*) src;
    for (size_t i = 0; i < n; i++)
        dstbuf[i] = srcbuf[i];
    return dstbuf;
}

int memcmp(const void *s1, const void *s2, size_t n) {
    const uint8_t *buf1 = (const uint8_t*) s1;
    const uint8_t *buf2 = (const uint8_t*) s2;
    for (size_t i = 0; i < n; i++) {
        if (buf1[i] < buf2[i])
            return -1;
        else if (buf1[i] > buf2[i])
            return 1;
    }

    return 0;
}

void *memmove(void *dest, const void *src, size_t n) {
    uint8_t *dstbuf       = (uint8_t*) dest;
    const uint8_t *srcbuf = (const uint8_t*) src;
    if (dstbuf < srcbuf) {
        for (size_t i = 0; i < n; i++)
            dstbuf[i]   = srcbuf[i];
    } else {
        for (size_t i = n; i != 0; i--)
            dstbuf[i-1] = srcbuf[i-1];
    }

    return dest;
}

int32_t strlen(char *buffer){
    int32_t count = 0;
    while(buffer[count]!='\0'){
        count++;
    }
    return count;
}

char* my_strtok(char* str, char delim) {
    static char* saved_token = NULL;
    char* token_start;

    if (str != NULL) {
        // New string, update saved_token
        saved_token = str;
    } else if (saved_token == NULL || *saved_token == '\0') {
        // No more tokens left
        return NULL;
    }

    // Find the start of the next token
    token_start = saved_token;

    // Skip leading delimiters
    while (*token_start == delim) {
        token_start++;
    }

    if (*token_start == '\0') {
        // No more tokens
        saved_token = NULL;
        return NULL;
    }

    // Find the end of the token
    char* token_end = token_start;
    while (*token_end != '\0' && *token_end != delim) {
        token_end++;
    }

    // Update saved_token for next call
    if (*token_end == '\0') {
        saved_token = token_end; // Point to the end of the string
    } else {
        *token_end = '\0';  // Null-terminate the token
        saved_token = token_end + 1;  // Move saved_token to next token
    }

    return token_start;
}