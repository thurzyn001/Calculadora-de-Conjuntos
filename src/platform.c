/* platform.c */
#include "platform.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <windows.h>
#define ISATTY _isatty
#define FILENO _fileno
#else
#include <sys/types.h>
#include <unistd.h>
#define ISATTY isatty
#define FILENO fileno
#endif

int platform_interactive(void)
{
    return ISATTY(FILENO(stdin)) && ISATTY(FILENO(stdout));
}

void platform_clear(void)
{
    if (!ISATTY(FILENO(stdout))) return;
    fputs("\033[2J\033[3J\033[H", stdout);
    fflush(stdout);
}

void platform_pause(void)
{
    char tmp[64];
    if (!platform_interactive()) return;
    printf("\n  Pressione ENTER para continuar...");
    fflush(stdout);
    platform_read_line(tmp, sizeof(tmp));
}

static void strip_eol(char *buf)
{
    size_t n = strlen(buf);
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = '\0';
}

static int read_line_stdio(char *buf, size_t n)
{
    if (!fgets(buf, (int)n, stdin)) { buf[0] = '\0'; return 1; }
    if (!strchr(buf, '\n') && !feof(stdin)) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
        buf[0] = '\0';
        return 2;
    }
    strip_eol(buf);
    return 0;
}

#ifdef _WIN32

void platform_init(void)
{
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(out, &mode))
        SetConsoleMode(out, mode | 0x0004 /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */);
}

int platform_read_line(char *buf, size_t n)
{
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode;
    if (!GetConsoleMode(h, &mode)) return read_line_stdio(buf, n);

    /* console interativo: ReadConsoleW preserva letras gregas e acentos */
    wchar_t w[2048];
    DWORD got = 0;
    int too_long = 0;
    size_t total = 0;
    for (;;) {
        if (!ReadConsoleW(h, w + total, (DWORD)(sizeof(w) / sizeof(w[0]) - 1 - total), &got, NULL)
            || got == 0) {
            buf[0] = '\0';
            return 1;
        }
        total += got;
        if (w[total - 1] == L'\n') break;
        if (total >= sizeof(w) / sizeof(w[0]) - 1) {
            /* estourou: descarta ate o fim da linha */
            too_long = 1;
            total = 0;
        }
    }
    if (too_long) { buf[0] = '\0'; return 2; }
    while (total > 0 && (w[total - 1] == L'\n' || w[total - 1] == L'\r')) total--;
    w[total] = L'\0';
    if (total == 1 && w[0] == 0x1A) { buf[0] = '\0'; return 1; }
    if (WideCharToMultiByte(CP_UTF8, 0, w, -1, buf, (int)n, NULL, NULL) == 0) {
        buf[0] = '\0';
        return 2;
    }
    return 0;
}

int platform_mkdir(const char *path)
{
    if (_mkdir(path) == 0 || errno == EEXIST) return 0;
    return -1;
}

#else

void platform_init(void) { }

int platform_read_line(char *buf, size_t n) { return read_line_stdio(buf, n); }

int platform_mkdir(const char *path)
{
    if (mkdir(path, 0755) == 0 || errno == EEXIST) return 0;
    return -1;
}

#endif
