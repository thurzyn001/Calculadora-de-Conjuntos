/* common.h - constantes e utilitarios compartilhados */
#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>
#include <stdint.h>

#define APP_NAME        "Calculadora de Conjuntos"
#define APP_VERSION     "1.0.0"

#define INPUT_MAX       4096   /* bytes por linha de entrada */
#define ELEM_MAX_CP     32     /* codepoints por elemento */
#define ELEM_MAX_BYTES  160    /* bytes por elemento (UTF-8) */
#define SET_MAX         2000   /* elementos por conjunto */
#define REL_MAX         5000   /* pares por relacao */
#define REL_TRANS_MAX   400    /* limite para teste de transitividade */
#define POWERSET_MAX    10     /* |A| maximo para listar P(A) */
#define CARTESIAN_LIST  400    /* maximo de pares listados no produto */

#define LOG_PATH        "logs/calculadora.log"
#define EXPORT_DIR      "exports"

/* ---- buffer de texto dinamico ---- */
typedef struct {
    char  *s;
    size_t len;
    size_t cap;
} StrBuf;

void  sb_init(StrBuf *sb);
void  sb_free(StrBuf *sb);
void  sb_clear(StrBuf *sb);
int   sb_puts(StrBuf *sb, const char *text);
int   sb_putc(StrBuf *sb, char c);
int   sb_printf(StrBuf *sb, const char *fmt, ...);
char *str_dup(const char *s);

#endif
