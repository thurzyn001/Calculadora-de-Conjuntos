/* common.c - StrBuf e str_dup */
#include "common.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void sb_init(StrBuf *sb)
{
    sb->s = NULL;
    sb->len = 0;
    sb->cap = 0;
}

void sb_free(StrBuf *sb)
{
    free(sb->s);
    sb_init(sb);
}

void sb_clear(StrBuf *sb)
{
    sb->len = 0;
    if (sb->s) sb->s[0] = '\0';
}

static int sb_reserve(StrBuf *sb, size_t extra)
{
    size_t need = sb->len + extra + 1;
    if (need <= sb->cap) return 0;
    size_t ncap = sb->cap ? sb->cap : 128;
    while (ncap < need) ncap *= 2;
    char *p = (char *)realloc(sb->s, ncap);
    if (!p) return -1;
    sb->s = p;
    sb->cap = ncap;
    return 0;
}

int sb_puts(StrBuf *sb, const char *text)
{
    size_t n = strlen(text);
    if (sb_reserve(sb, n) != 0) return -1;
    memcpy(sb->s + sb->len, text, n + 1);
    sb->len += n;
    return 0;
}

int sb_putc(StrBuf *sb, char c)
{
    if (sb_reserve(sb, 1) != 0) return -1;
    sb->s[sb->len++] = c;
    sb->s[sb->len] = '\0';
    return 0;
}

int sb_printf(StrBuf *sb, const char *fmt, ...)
{
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    int n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0) { va_end(ap2); return -1; }
    if (sb_reserve(sb, (size_t)n) != 0) { va_end(ap2); return -1; }
    vsnprintf(sb->s + sb->len, (size_t)n + 1, fmt, ap2);
    va_end(ap2);
    sb->len += (size_t)n;
    return 0;
}

char *str_dup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = (char *)malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}
