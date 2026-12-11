/* utf8.c - validacao estrita de UTF-8 */
#include "utf8.h"

#include <string.h>

int utf8_decode(const char *s, uint32_t *cp)
{
    const unsigned char *u = (const unsigned char *)s;
    unsigned char c = u[0];
    int n;
    uint32_t v;

    if (c == 0) return 0;
    if (c < 0x80) { *cp = c; return 1; }
    if (c >= 0xC2 && c <= 0xDF)      { n = 2; v = c & 0x1F; }
    else if ((c & 0xF0) == 0xE0)     { n = 3; v = c & 0x0F; }
    else if (c >= 0xF0 && c <= 0xF4) { n = 4; v = c & 0x07; }
    else return 0;

    for (int i = 1; i < n; i++) {
        if ((u[i] & 0xC0) != 0x80) return 0;
        v = (v << 6) | (u[i] & 0x3F);
    }
    if (n == 3 && v < 0x800) return 0;
    if (n == 4 && (v < 0x10000 || v > 0x10FFFF)) return 0;
    if (v >= 0xD800 && v <= 0xDFFF) return 0;
    *cp = v;
    return n;
}

int utf8_valid(const char *s)
{
    uint32_t cp;
    while (*s) {
        int n = utf8_decode(s, &cp);
        if (n == 0) return 0;
        s += n;
    }
    return 1;
}

size_t utf8_count(const char *s)
{
    size_t n = 0;
    uint32_t cp;
    while (*s) {
        int k = utf8_decode(s, &cp);
        if (k == 0) k = 1;
        s += k;
        n++;
    }
    return n;
}

int utf8_has_control(const char *s)
{
    uint32_t cp;
    while (*s) {
        int n = utf8_decode(s, &cp);
        if (n == 0) return 1;
        if (cp < 0x20 || (cp >= 0x7F && cp <= 0x9F)) return 1;
        s += n;
    }
    return 0;
}

void utf8_trim(char *s)
{
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' ||
                       s[len - 1] == '\r' || s[len - 1] == '\n'))
        s[--len] = '\0';
    size_t start = 0;
    while (s[start] == ' ' || s[start] == '\t') start++;
    if (start > 0) memmove(s, s + start, len - start + 1);
}
