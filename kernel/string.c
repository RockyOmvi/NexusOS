/* ============================================================================
 * NexusOS - String Utility Functions Implementation
 * ============================================================================ */

#include "string.h"

void* memset(void* dest, int val, size_t count) {
    uint8_t* d = (uint8_t*)dest;
    while (count--) {
        *d++ = (uint8_t)val;
    }
    return dest;
}

void* memcpy(void* dest, const void* src, size_t count) {
    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;
    while (count--) {
        *d++ = *s++;
    }
    return dest;
}

void* memmove(void* dest, const void* src, size_t count) {
    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;
    if (d < s) {
        while (count--) {
            *d++ = *s++;
        }
    } else {
        d += count;
        s += count;
        while (count--) {
            *--d = *--s;
        }
    }
    return dest;
}

int memcmp(const void* s1, const void* s2, size_t count) {
    const uint8_t* p1 = (const uint8_t*)s1;
    const uint8_t* p2 = (const uint8_t*)s2;
    while (count--) {
        if (*p1 != *p2) return *p1 - *p2;
        p1++;
        p2++;
    }
    return 0;
}

size_t strlen(const char* str) {
    size_t len = 0;
    while (str[len]) len++;
    return len;
}

int strcmp(const char* s1, const char* s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(uint8_t*)s1 - *(uint8_t*)s2;
}

int strncmp(const char* s1, const char* s2, size_t n) {
    while (n && *s1 && (*s1 == *s2)) {
        s1++;
        s2++;
        n--;
    }
    if (n == 0) return 0;
    return *(uint8_t*)s1 - *(uint8_t*)s2;
}

char* strcpy(char* dest, const char* src) {
    char* d = dest;
    while ((*d++ = *src++));
    return dest;
}

char* strncpy(char* dest, const char* src, size_t n) {
    char* d = dest;
    while (n && (*d++ = *src++)) n--;
    while (n--) *d++ = '\0';
    return dest;
}

char* strcat(char* dest, const char* src) {
    char* d = dest;
    while (*d) d++;
    while ((*d++ = *src++));
    return dest;
}

void itoa(int value, char* str, int base) {
    char* p = str;
    char* p1, *p2;
    int divisor = 10;
    unsigned int uvalue = value;

    if (base == 16) divisor = 16;
    else if (base == 8) divisor = 8;
    else if (base == 2) divisor = 2;

    /* Handle negative numbers for base 10 */
    if (value < 0 && base == 10) {
        *p++ = '-';
        str++;
        uvalue = (unsigned int)(-value);
    }

    /* Generate digits in reverse */
    do {
        int remainder = uvalue % divisor;
        *p++ = (remainder < 10) ? remainder + '0' : remainder - 10 + 'a';
    } while (uvalue /= divisor);

    *p = '\0';

    /* Reverse the string */
    p1 = str;
    p2 = p - 1;
    while (p1 < p2) {
        char tmp = *p1;
        *p1 = *p2;
        *p2 = tmp;
        p1++;
        p2--;
    }
}

void utoa(uint32_t value, char* str, int base) {
    char* p = str;
    char* p1, *p2;
    unsigned int divisor = 10;

    if (base == 16) divisor = 16;
    else if (base == 8) divisor = 8;
    else if (base == 2) divisor = 2;

    do {
        int remainder = value % divisor;
        *p++ = (remainder < 10) ? remainder + '0' : remainder - 10 + 'a';
    } while (value /= divisor);

    *p = '\0';

    p1 = str;
    p2 = p - 1;
    while (p1 < p2) {
        char tmp = *p1;
        *p1 = *p2;
        *p2 = tmp;
        p1++;
        p2--;
    }
}

int atoi(const char* str) {
    int res = 0, sign = 1, i = 0;
    if (str[0] == '-') { sign = -1; i++; }
    for (; str[i] >= '0' && str[i] <= '9'; i++)
        res = res * 10 + str[i] - '0';
    return sign * res;
}
