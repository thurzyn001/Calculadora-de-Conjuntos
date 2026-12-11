/* input.c */
#include "input.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "greek.h"
#include "logger.h"
#include "platform.h"
#include "utf8.h"

void input_error(const char *fmt, ...)
{
    char msg[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    printf("  [ERRO] %s\n", msg);
    log_write(LOG_WARN, "entrada rejeitada: %s", msg);
}

InStatus input_line(const char *prompt, char *buf, size_t n)
{
    printf("%s", prompt);
    fflush(stdout);
    int rc = platform_read_line(buf, n);
    if (rc == 1) return IN_EOF;
    if (rc == 2) {
        input_error("entrada longa demais (maximo %d bytes).", INPUT_MAX - 1);
        return IN_INVALID;
    }
    utf8_trim(buf);
    if (!utf8_valid(buf)) {
        input_error("a entrada contem bytes que nao sao UTF-8 valido.");
        return IN_INVALID;
    }
    if (!*buf) return IN_EMPTY;
    return IN_OK;
}

int input_nonempty(const char *prompt, char *buf, size_t n)
{
    for (;;) {
        InStatus st = input_line(prompt, buf, n);
        if (st == IN_EOF) return 0;
        if (st == IN_OK) return 1;
        if (st == IN_EMPTY) input_error("entrada vazia. Informe um valor.");
    }
}

int input_menu(const char *prompt, int min, int max)
{
    char buf[INPUT_MAX];
    for (;;) {
        if (!input_nonempty(prompt, buf, sizeof(buf))) return -1;
        int ok = 1;
        for (const char *p = buf; *p; p++)
            if (!isdigit((unsigned char)*p)) ok = 0;
        if (ok && strlen(buf) < 6) {
            int v = atoi(buf);
            if (v >= min && v <= max) return v;
        }
        input_error("opcao invalida '%.30s'. Digite um numero de %d a %d.", buf, min, max);
    }
}

int input_set(const char *prompt, Set *out, int allow_empty)
{
    char buf[INPUT_MAX], err[300];
    unsigned dups;
    for (;;) {
        if (!input_nonempty(prompt, buf, sizeof(buf))) return 0;
        greek_clear_notes();
        if (set_parse(buf, out, allow_empty, &dups, err, sizeof(err)) != 0) {
            input_error("%s", err);
            continue;
        }
        greek_print_notes();
        if (dups)
            printf("  [AVISO] %u elemento(s) repetido(s) ignorado(s) (conjuntos nao tem repeticao).\n", dups);
        return 1;
    }
}
