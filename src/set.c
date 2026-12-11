/* set.c */
#include "set.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greek.h"
#include "utf8.h"

/* ------------------------------------------------------------------ */
/* Elementos                                                           */
/* ------------------------------------------------------------------ */

int elem_to_double(const char *s, double *v)
{
    if (!*s) return 0;
    for (const char *p = s; *p; p++)
        if (!strchr("0123456789+-.eE", *p)) return 0;
    char *end;
    double d = strtod(s, &end);
    if (end == s || *end != '\0' || !isfinite(d)) return 0;
    *v = d;
    return 1;
}

int elem_normalize(const char *raw, char *out, size_t outsz, char *err, size_t errsz)
{
    char conv[ELEM_MAX_BYTES * 2];
    const char *in = raw;
    if (!raw || !*raw) {
        snprintf(err, errsz, "elemento vazio");
        return -1;
    }
    if (!utf8_valid(raw)) {
        snprintf(err, errsz, "sequencia UTF-8 invalida no elemento");
        return -1;
    }
    if (strlen(raw) < ELEM_MAX_BYTES) {
        if (greek_convert_token(raw, conv, sizeof(conv), err, errsz) != 0) return -1;
        in = conv;
    }
    if (!utf8_valid(in)) {
        snprintf(err, errsz, "sequencia UTF-8 invalida no elemento");
        return -1;
    }
    if (utf8_has_control(in)) {
        snprintf(err, errsz, "elemento '%s' contem caractere de controle", in);
        return -1;
    }
    if (utf8_count(in) > ELEM_MAX_CP || strlen(in) >= ELEM_MAX_BYTES || strlen(in) >= outsz) {
        snprintf(err, errsz, "elemento '%.20s...' excede %d caracteres", in, ELEM_MAX_CP);
        return -1;
    }
    for (const char *p = in; *p; p++) {
        if (strchr("(){}", *p)) {
            snprintf(err, errsz, "elemento '%s' contem o caractere reservado '%c'", in, *p);
            return -1;
        }
    }
    double d;
    if (elem_to_double(in, &d)) {
        if (d == 0.0) d = 0.0;                 /* elimina -0 */
        snprintf(out, outsz, "%.12g", d);
    } else {
        strcpy(out, in);
    }
    return 0;
}

int elem_cmp(const char *a, const char *b)
{
    double da, db;
    int na = elem_to_double(a, &da);
    int nb = elem_to_double(b, &db);
    if (na && nb) return (da > db) - (da < db);
    if (na) return -1;
    if (nb) return 1;
    return strcmp(a, b);        /* ordem de bytes UTF-8 == ordem de codepoints */
}

/* ------------------------------------------------------------------ */
/* Ciclo de vida                                                       */
/* ------------------------------------------------------------------ */

void set_init(Set *s)
{
    s->v = NULL;
    s->n = 0;
    s->cap = 0;
}

void set_free(Set *s)
{
    for (size_t i = 0; i < s->n; i++) free(s->v[i]);
    free(s->v);
    set_init(s);
}

int set_has(const Set *s, const char *elem)
{
    for (size_t i = 0; i < s->n; i++)
        if (strcmp(s->v[i], elem) == 0) return 1;
    return 0;
}

/* insere sem verificar duplicidade (uso interno) */
static int set_push(Set *s, const char *elem)
{
    if (s->n >= SET_MAX) return -1;
    if (s->n == s->cap) {
        size_t nc = s->cap ? s->cap * 2 : 16;
        char **p = (char **)realloc(s->v, nc * sizeof(char *));
        if (!p) return -1;
        s->v = p;
        s->cap = nc;
    }
    char *d = str_dup(elem);
    if (!d) return -1;
    s->v[s->n++] = d;
    return 0;
}

int set_add(Set *s, const char *elem)
{
    if (set_has(s, elem)) return 0;
    return set_push(s, elem) == 0 ? 1 : -1;
}

int set_clone(const Set *src, Set *dst)
{
    set_init(dst);
    for (size_t i = 0; i < src->n; i++) {
        if (set_push(dst, src->v[i]) != 0) { set_free(dst); return -1; }
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Entrada                                                             */
/* ------------------------------------------------------------------ */

static int is_ws(char c) { return c == ' ' || c == '\t'; }

static int add_token(Set *out, char *tok, unsigned *dups, size_t pos,
                     char *err, size_t errsz)
{
    char norm[ELEM_MAX_BYTES + 8];
    char msg[200];
    utf8_trim(tok);
    if (!*tok) {
        snprintf(err, errsz, "elemento vazio na posicao %zu (virgulas seguidas ou sobrando)", pos);
        return -1;
    }
    if (elem_normalize(tok, norm, sizeof(norm), msg, sizeof(msg)) != 0) {
        snprintf(err, errsz, "posicao %zu: %s", pos, msg);
        return -1;
    }
    int r = set_add(out, norm);
    if (r < 0) {
        snprintf(err, errsz, "limite de %d elementos excedido", SET_MAX);
        return -1;
    }
    if (r == 0 && dups) (*dups)++;
    return 0;
}

int set_parse(const char *line, Set *out, int allow_empty, unsigned *dups,
              char *err, size_t errsz)
{
    char buf[INPUT_MAX];
    int braces = 0;

    set_init(out);
    if (dups) *dups = 0;
    if (strlen(line) >= sizeof(buf)) {
        snprintf(err, errsz, "entrada longa demais");
        return -1;
    }
    strcpy(buf, line);
    utf8_trim(buf);
    if (!utf8_valid(buf)) {
        snprintf(err, errsz, "a entrada contem bytes que nao sao UTF-8 valido");
        return -1;
    }
    if (strcmp(buf, "\xE2\x88\x85") == 0) {       /* simbolo do conjunto vazio */
        if (!allow_empty) { snprintf(err, errsz, "conjunto vazio nao permitido aqui"); return -1; }
        return 0;
    }

    size_t len = strlen(buf);
    if (len && buf[0] == '{') {
        if (buf[len - 1] != '}') {
            snprintf(err, errsz, "chave '{' sem fechamento '}'");
            return -1;
        }
        buf[len - 1] = '\0';
        memmove(buf, buf + 1, len - 1);
        braces = 1;
        utf8_trim(buf);
    } else if (len && buf[len - 1] == '}') {
        snprintf(err, errsz, "chave '}' sem abertura '{'");
        return -1;
    }

    if (!*buf) {
        if (braces && allow_empty) return 0;
        snprintf(err, errsz, braces ? "conjunto vazio nao permitido aqui"
                                    : "entrada sem elementos (use {} para conjunto vazio)");
        return -1;
    }

    size_t pos = 0;
    int ok = 0;
    if (strpbrk(buf, ",;")) {
        char *p = buf;
        for (;;) {
            char *sep = strpbrk(p, ",;");
            char saved = sep ? *sep : '\0';
            if (sep) *sep = '\0';
            pos++;
            char *t = p;
            utf8_trim(t);
            for (char *q = t; *q; q++) {
                if (is_ws(*q)) {
                    snprintf(err, errsz, "posicao %zu: '%s' contem espaco (separe elementos por virgula)", pos, t);
                    goto fail;
                }
            }
            if (add_token(out, t, dups, pos, err, errsz) != 0) goto fail;
            if (!sep) break;
            (void)saved;
            p = sep + 1;
        }
        ok = 1;
    } else {
        char *p = buf;
        while (*p) {
            while (is_ws(*p)) p++;
            if (!*p) break;
            char *e = p;
            while (*e && !is_ws(*e)) e++;
            char keep = *e;
            *e = '\0';
            pos++;
            if (add_token(out, p, dups, pos, err, errsz) != 0) goto fail;
            if (!keep) break;
            p = e + 1;
        }
        ok = 1;
    }
    if (ok && out->n == 0 && !allow_empty) {
        snprintf(err, errsz, "conjunto vazio nao permitido aqui");
        goto fail;
    }
    return 0;
fail:
    set_free(out);
    return -1;
}

/* ------------------------------------------------------------------ */
/* Ordenacao: merge sort recursivo                                     */
/* ------------------------------------------------------------------ */

static void merge_sort_rec(char **a, char **tmp, size_t lo, size_t hi, int desc)
{
    if (hi - lo < 2) return;
    size_t mid = lo + (hi - lo) / 2;
    merge_sort_rec(a, tmp, lo, mid, desc);
    merge_sort_rec(a, tmp, mid, hi, desc);

    size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        int c = elem_cmp(a[i], a[j]);
        if (desc) c = -c;
        tmp[k++] = (c <= 0) ? a[i++] : a[j++];     /* <= garante estabilidade */
    }
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi)  tmp[k++] = a[j++];
    memcpy(a + lo, tmp + lo, (hi - lo) * sizeof(char *));
}

void set_sort(Set *s, int desc)
{
    if (s->n < 2) return;
    char **tmp = (char **)malloc(s->n * sizeof(char *));
    if (!tmp) return;
    merge_sort_rec(s->v, tmp, 0, s->n, desc);
    free(tmp);
}

int set_is_sorted(const Set *s)
{
    for (size_t i = 1; i < s->n; i++)
        if (elem_cmp(s->v[i - 1], s->v[i]) > 0) return 0;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Busca                                                               */
/* ------------------------------------------------------------------ */

long set_bsearch(const Set *s, const char *elem, unsigned *steps)
{
    long lo = 0, hi = (long)s->n - 1;
    unsigned st = 0;
    while (lo <= hi) {
        long mid = lo + (hi - lo) / 2;
        int c = elem_cmp(s->v[mid], elem);
        st++;
        if (c == 0) { if (steps) *steps = st; return mid; }
        if (c < 0) lo = mid + 1; else hi = mid - 1;
    }
    if (steps) *steps = st;
    return -1;
}

long set_lsearch(const Set *s, const char *elem, unsigned *steps)
{
    unsigned st = 0;
    for (size_t i = 0; i < s->n; i++) {
        st++;
        if (strcmp(s->v[i], elem) == 0) { if (steps) *steps = st; return (long)i; }
    }
    if (steps) *steps = st;
    return -1;
}

/* ------------------------------------------------------------------ */
/* Operacoes                                                           */
/* ------------------------------------------------------------------ */

/* Clone ordenado, usado para permitir busca binaria nas operacoes. */
static int sorted_clone(const Set *s, Set *out)
{
    if (set_clone(s, out) != 0) return -1;
    set_sort(out, 0);
    return 0;
}

typedef enum { OP_UNION, OP_INTER, OP_DIFF, OP_SYMDIFF } OpKind;

static int combine(const Set *a, const Set *b, Set *out, OpKind op)
{
    Set sa, sb;
    int rc = -1;
    set_init(out);
    if (sorted_clone(a, &sa) != 0) return -1;
    if (sorted_clone(b, &sb) != 0) { set_free(&sa); return -1; }

    for (size_t i = 0; i < sa.n; i++) {
        int in_b = set_bsearch(&sb, sa.v[i], NULL) >= 0;
        int keep = 0;
        switch (op) {
            case OP_UNION:   keep = 1; break;
            case OP_INTER:   keep = in_b; break;
            case OP_DIFF:    keep = !in_b; break;
            case OP_SYMDIFF: keep = !in_b; break;
        }
        if (keep && set_push(out, sa.v[i]) != 0) goto done;
    }
    if (op == OP_UNION || op == OP_SYMDIFF) {
        for (size_t i = 0; i < sb.n; i++) {
            int in_a = set_bsearch(&sa, sb.v[i], NULL) >= 0;
            if (!in_a && set_push(out, sb.v[i]) != 0) goto done;
        }
    }
    set_sort(out, 0);
    rc = 0;
done:
    set_free(&sa);
    set_free(&sb);
    if (rc != 0) set_free(out);
    return rc;
}

int set_union(const Set *a, const Set *b, Set *out)        { return combine(a, b, out, OP_UNION); }
int set_intersection(const Set *a, const Set *b, Set *out) { return combine(a, b, out, OP_INTER); }
int set_difference(const Set *a, const Set *b, Set *out)   { return combine(a, b, out, OP_DIFF); }
int set_symdiff(const Set *a, const Set *b, Set *out)      { return combine(a, b, out, OP_SYMDIFF); }
int set_complement(const Set *u, const Set *a, Set *out)   { return combine(u, a, out, OP_DIFF); }

int set_is_subset(const Set *a, const Set *b)
{
    for (size_t i = 0; i < a->n; i++)
        if (!set_has(b, a->v[i])) return 0;
    return 1;
}

int set_equal(const Set *a, const Set *b)
{
    return a->n == b->n && set_is_subset(a, b);
}

int set_disjoint(const Set *a, const Set *b)
{
    for (size_t i = 0; i < a->n; i++)
        if (set_has(b, a->v[i])) return 0;
    return 1;
}

void set_format(const Set *s, StrBuf *sb)
{
    sb_putc(sb, '{');
    for (size_t i = 0; i < s->n; i++) {
        if (i) sb_puts(sb, ", ");
        sb_puts(sb, s->v[i]);
    }
    sb_putc(sb, '}');
}
