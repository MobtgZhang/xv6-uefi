#include "types.h"
#include "defs.h"

void *memset(void *dst, int c, size_t n)
{
    uint8 *d = (uint8*)dst;
    while (n--)
        *d++ = (uint8)c;
    return dst;
}

void *memcpy(void *dst, const void *src, size_t n)
{
    uint8 *d = (uint8*)dst;
    const uint8 *s = (const uint8*)src;
    while (n--)
        *d++ = *s++;
    return dst;
}

void *memmove(void *dst, const void *src, size_t n)
{
    uint8 *d = (uint8*)dst;
    const uint8 *s = (const uint8*)src;
    if (d < s) {
        while (n--)
            *d++ = *s++;
    } else {
        d += n;
        s += n;
        while (n--)
            *--d = *--s;
    }
    return dst;
}

int memcmp(const void *v1, const void *v2, size_t n)
{
    const uint8 *s1 = v1;
    const uint8 *s2 = v2;
    while (n--) {
        if (*s1 != *s2)
            return *s1 - *s2;
        s1++;
        s2++;
    }
    return 0;
}

size_t strlen(const char *s)
{
    size_t n = 0;
    while (s[n]) n++;
    return n;
}

int strcmp(const char *s1, const char *s2)
{
    while (*s1 && *s1 == *s2) {
        s1++;
        s2++;
    }
    return (uint8)*s1 - (uint8)*s2;
}

int strncmp(const char *s1, const char *s2, size_t n)
{
    while (n > 0 && *s1 && *s1 == *s2) {
        s1++;
        s2++;
        n--;
    }
    if (n == 0) return 0;
    return (uint8)*s1 - (uint8)*s2;
}

char *strcpy(char *dst, const char *src)
{
    char *d = dst;
    while ((*d++ = *src++))
        ;
    return dst;
}

char *strncpy(char *dst, const char *src, size_t n)
{
    char *d = dst;
    while (n > 0 && *src) {
        *d++ = *src++;
        n--;
    }
    while (n > 0) {
        *d++ = 0;
        n--;
    }
    return dst;
}

char *strcat(char *dst, const char *src)
{
    char *d = dst + strlen(dst);
    while ((*d++ = *src++))
        ;
    return dst;
}

char *strchr(const char *s, int c)
{
    while (*s) {
        if (*s == c)
            return (char*)s;
        s++;
    }
    return NULL;
}

static void reverse(char *s, int len)
{
    int i = 0, j = len - 1;
    while (i < j) {
        char tmp = s[i];
        s[i] = s[j];
        s[j] = tmp;
        i++;
        j--;
    }
}

void itoa(int64 num, char *buf, int base)
{
    int i = 0;
    int neg = 0;

    if (num == 0) {
        buf[0] = '0';
        buf[1] = 0;
        return;
    }

    if (base == 10 && num < 0) {
        neg = 1;

    }

    uint64 unum = neg ? 0 - (uint64)num : (uint64)num;
    while (unum != 0) {
        uint64 rem = unum % base;
        buf[i++] = (rem > 9) ? (rem - 10) + 'a' : rem + '0';
        unum /= base;
    }

    if (neg)
        buf[i++] = '-';

    buf[i] = 0;
    reverse(buf, i);
}

void utoa(uint64 num, char *buf, int base)
{
    int i = 0;

    if (num == 0) {
        buf[0] = '0';
        buf[1] = 0;
        return;
    }

    while (num != 0) {
        uint64 rem = num % base;
        buf[i++] = (rem > 9) ? (rem - 10) + 'a' : rem + '0';
        num /= base;
    }

    buf[i] = 0;
    reverse(buf, i);
}

char *safestrcpy(char *dst, const char *src, int len)
{
    if (len > 0) {
        size_t count = 0;
        while (count + 1 < (size_t)len && src[count]) {
            dst[count] = src[count];
            count++;
        }
        dst[count] = 0;
    }
    return dst;
}
