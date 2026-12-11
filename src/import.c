/* import.c */
#include "import.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "utf8.h"

#define IMPORT_MAX_BYTES (1024 * 1024)

static char *read_file(const char *path, char *err, size_t errsz)
{
    FILE *f = fopen(path, "rb");
    if (!f) { snprintf(err, errsz, "nao foi possivel abrir '%s'", path); return NULL; }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0) { fclose(f); snprintf(err, errsz, "arquivo vazio"); return NULL; }
    if (n > IMPORT_MAX_BYTES) { fclose(f); snprintf(err, errsz, "arquivo maior que 1 MB"); return NULL; }
    char *buf = (char *)malloc((size_t)n + 1);
    if (!buf) { fclose(f); snprintf(err, errsz, "memoria insuficiente"); return NULL; }
    size_t got = fread(buf, 1, (size_t)n, f);
    fclose(f);
    buf[got] = '\0';
    if (memchr(buf, '\0', got) != NULL && strlen(buf) != got) {
        free(buf);
        snprintf(err, errsz, "o arquivo contem bytes nulos (nao e texto)");
        return NULL;
    }
    if (!utf8_valid(buf)) {
        free(buf);
        snprintf(err, errsz, "o arquivo nao esta codificado em UTF-8 valido");
        return NULL;
    }
    return buf;
}

static Set *target(const char *name, Set *A, Set *B, Set *U)
{
    if (!strcmp(name, "A") || !strcmp(name, "a")) return A;
    if (!strcmp(name, "B") || !strcmp(name, "b")) return B;
    if (!strcmp(name, "U") || !strcmp(name, "u")) return U;
    return NULL;
}

static int import_keyvalue(char *text, Set *A, Set *B, Set *U, int *got, char *err, size_t errsz)
{
    int lineno = 0;
    char *save = text;
    while (save && *save) {
        char *nl = strchr(save, '\n');
        if (nl) *nl = '\0';
        char *line = save;
        save = nl ? nl + 1 : NULL;
        lineno++;
        utf8_trim(line);
        if (!*line || *line == '#') continue;
        char *eq = strchr(line, '=');
        if (!eq) { snprintf(err, errsz, "linha %d: esperado 'NOME = elementos'", lineno); return -1; }
        *eq = '\0';
        char *name = line, *val = eq + 1;
        utf8_trim(name);
        utf8_trim(val);
        Set *t = target(name, A, B, U);
        if (!t) { snprintf(err, errsz, "linha %d: conjunto '%s' desconhecido (use A, B ou U)", lineno, name); return -1; }
        int idx = (t == A) ? 0 : (t == B) ? 1 : 2;
        if (got[idx]) { snprintf(err, errsz, "linha %d: conjunto %s definido duas vezes", lineno, name); return -1; }
        char msg[200];
        Set tmp;
        if (set_parse(val, &tmp, 1, NULL, msg, sizeof(msg)) != 0) {
            snprintf(err, errsz, "linha %d: %s", lineno, msg);
            return -1;
        }
        set_free(t);
        *t = tmp;
        got[idx] = 1;
    }
    return 0;
}

static int import_columns(char *text, Set *A, Set *B, Set *U, int *got, char *err, size_t errsz)
{
    char delim = strchr(text, ';') ? ';' : ',';
    Set *cols[3] = { NULL, NULL, NULL };
    int ncols = 0, lineno = 0;
    char *save = text;

    while (save && *save) {
        char *nl = strchr(save, '\n');
        if (nl) *nl = '\0';
        char *line = save;
        save = nl ? nl + 1 : NULL;
        lineno++;
        utf8_trim(line);
        if (!*line) continue;

        int c = 0;
        char *p = line;
        for (;;) {
            char *sep = strchr(p, delim);
            if (sep) *sep = '\0';
            utf8_trim(p);
            size_t pl = strlen(p);
            if (pl >= 2 && p[0] == '"' && p[pl - 1] == '"') { p[pl - 1] = '\0'; p++; utf8_trim(p); }
            if (ncols == 0) {                        /* cabecalho */
                if (c > 2) { snprintf(err, errsz, "cabecalho com mais de 3 colunas (A;B;U)"); return -1; }
                Set *t = target(p, A, B, U);
                if (!t) { snprintf(err, errsz, "cabecalho: coluna '%s' desconhecida (use A, B ou U)", p); return -1; }
                int idx = (t == A) ? 0 : (t == B) ? 1 : 2;
                if (got[idx]) { snprintf(err, errsz, "cabecalho: coluna %s repetida", p); return -1; }
                got[idx] = 1;
                cols[c] = t;
            } else if (*p) {
                if (c >= ncols) { snprintf(err, errsz, "linha %d: mais celulas que colunas no cabecalho", lineno); return -1; }
                char norm[ELEM_MAX_BYTES + 8], msg[200];
                if (elem_normalize(p, norm, sizeof(norm), msg, sizeof(msg)) != 0) {
                    snprintf(err, errsz, "linha %d, coluna %d: %s", lineno, c + 1, msg);
                    return -1;
                }
                if (set_add(cols[c], norm) < 0) {
                    snprintf(err, errsz, "limite de %d elementos excedido", SET_MAX);
                    return -1;
                }
            }
            c++;
            if (!sep) break;
            p = sep + 1;
        }
        if (ncols == 0) ncols = c;
    }
    if (ncols == 0) { snprintf(err, errsz, "cabecalho nao encontrado"); return -1; }
    return 0;
}

int import_sets(const char *path, Set *A, Set *B, Set *U, char *err, size_t errsz)
{
    int got[3] = { 0, 0, 0 };
    char *text = read_file(path, err, errsz);
    set_init(A); set_init(B); set_init(U);
    if (!text) return -1;

    char *start = text;
    if ((unsigned char)start[0] == 0xEF && (unsigned char)start[1] == 0xBB && (unsigned char)start[2] == 0xBF)
        start += 3;
    for (char *c = start; *c; c++) if (*c == '\r') *c = ' ';

    /* decide o formato: alguma linha util contem '=' ? */
    int kv = 0;
    {
        char *copy = str_dup(start);
        char *ln = copy;
        while (ln && *ln) {
            char *nl = strchr(ln, '\n');
            if (nl) *nl = '\0';
            utf8_trim(ln);
            if (*ln && *ln != '#') { kv = strchr(ln, '=') != NULL; break; }
            ln = nl ? nl + 1 : NULL;
        }
        free(copy);
    }

    int rc = kv ? import_keyvalue(start, A, B, U, got, err, errsz)
                : import_columns(start, A, B, U, got, err, errsz);
    free(text);
    if (rc != 0) goto fail;

    if (!got[0] || !got[1]) {
        snprintf(err, errsz, "o arquivo deve definir A e B");
        goto fail;
    }
    if (!got[2]) {
        if (set_union(A, B, U) != 0) { snprintf(err, errsz, "memoria insuficiente"); goto fail; }
    } else if (!set_is_subset(A, U) || !set_is_subset(B, U)) {
        snprintf(err, errsz, "U deve conter todos os elementos de A e B");
        goto fail;
    }
    return 0;
fail:
    set_free(A); set_free(B); set_free(U);
    return -1;
}
