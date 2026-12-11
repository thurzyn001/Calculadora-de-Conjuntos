/* logger.c */
#include "logger.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static FILE *g_log = NULL;
static char  g_path[260];

int log_init(const char *path)
{
    strncpy(g_path, path, sizeof(g_path) - 1);
    g_path[sizeof(g_path) - 1] = '\0';
    g_log = fopen(path, "ab");
    if (!g_log) return -1;
    log_write(LOG_INFO, "sessao iniciada");
    return 0;
}

void log_close(void)
{
    if (g_log) {
        log_write(LOG_INFO, "sessao encerrada");
        fclose(g_log);
        g_log = NULL;
    }
}

void log_write(LogLevel lvl, const char *fmt, ...)
{
    static const char *names[] = { "INFO ", "WARN ", "ERROR" };
    if (!g_log) return;
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    char stamp[32];
    strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", tm);
    fprintf(g_log, "[%s] %s ", stamp, names[lvl]);
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    va_end(ap);
    fputc('\n', g_log);
    fflush(g_log);
}

void log_print_tail(int n)
{
    FILE *f = fopen(g_path, "rb");
    if (!f) { printf("  Nenhum registro disponivel.\n"); return; }
    char **ring = (char **)calloc((size_t)n, sizeof(char *));
    char line[1024];
    long count = 0;
    if (!ring) { fclose(f); return; }
    while (fgets(line, sizeof(line), f)) {
        size_t idx = (size_t)(count % n);
        free(ring[idx]);
        ring[idx] = (char *)malloc(strlen(line) + 1);
        if (ring[idx]) strcpy(ring[idx], line);
        count++;
    }
    fclose(f);
    long start = count > n ? count - n : 0;
    for (long i = start; i < count; i++) {
        const char *l = ring[(size_t)(i % n)];
        if (l) fputs(l, stdout);
    }
    for (int i = 0; i < n; i++) free(ring[i]);
    free(ring);
    if (count == 0) printf("  Registro vazio.\n");
}
