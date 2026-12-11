/* venn.c */
#include "venn.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utf8.h"

#define CW        22     /* largura de cada celula */
#define MAXLINES  6      /* linhas de elementos por celula */

typedef struct {
    char *line[MAXLINES + 1];
    int   n;
} Cell;

static void cell_free(Cell *c)
{
    for (int i = 0; i < c->n; i++) free(c->line[i]);
    c->n = 0;
}

static void cell_push(Cell *c, const StrBuf *sb)
{
    if (c->n < MAXLINES + 1) c->line[c->n++] = str_dup(sb->s ? sb->s : "");
}

/* distribui os elementos em linhas de ate width codepoints */
static void wrap_items(const Set *s, int width, int maxlines, Cell *c)
{
    Set t;
    StrBuf cur;
    size_t i;
    memset(c, 0, sizeof(*c));
    if (s->n == 0) {
        sb_init(&cur);
        sb_puts(&cur, "-");
        cell_push(c, &cur);
        sb_free(&cur);
        return;
    }
    set_clone(s, &t);
    set_sort(&t, 0);
    sb_init(&cur);
    for (i = 0; i < t.n; i++) {
        size_t w = utf8_count(t.v[i]);
        int need = (int)w + (cur.len ? 2 : 0);   /* ", " */
        if (cur.len && (int)utf8_count(cur.s) + need > width) {
            sb_putc(&cur, ',');                   /* fecha a linha com virgula */
            cell_push(c, &cur);
            sb_clear(&cur);
            if (c->n >= maxlines) break;
        }
        if (cur.len) sb_puts(&cur, ", ");
        if ((int)w > width) {                     /* elemento maior que a celula */
            size_t cut = 0;
            for (int k = 0; k < width - 3; k++) {
                uint32_t cp;
                int b = utf8_decode(t.v[i] + cut, &cp);
                cut += b ? (size_t)b : 1;
            }
            sb_printf(&cur, "%.*s...", (int)cut, t.v[i]);
        } else {
            sb_puts(&cur, t.v[i]);
        }
    }
    if (i < t.n) {
        /* nao coube: ultima linha indica o restante */
        size_t rest = t.n - i;
        sb_clear(&cur);
        sb_printf(&cur, "... (+%zu)", rest);
        cell_push(c, &cur);
    } else if (cur.len) {
        cell_push(c, &cur);
    }
    sb_free(&cur);
    set_free(&t);
}

static void pad(StrBuf *sb, const char *s, int width)
{
    int n = (int)utf8_count(s);
    sb_puts(sb, s);
    for (int i = n; i < width; i++) sb_putc(sb, ' ');
}

static void rule(StrBuf *sb)
{
    for (int k = 0; k < 3; k++) {
        sb_putc(sb, '+');
        for (int i = 0; i < CW; i++) sb_putc(sb, '-');
    }
    sb_puts(sb, "+\n");
}

static void bar(StrBuf *sb, int from, int to, const char *label, int label_at)
{
    int total = 3 * CW + 4;
    char *buf = (char *)malloc((size_t)total + 1);
    if (!buf) return;
    memset(buf, ' ', (size_t)total);
    buf[total] = '\0';
    for (int i = from; i <= to; i++) buf[i] = '-';
    buf[from] = '[';
    buf[to] = ']';
    memcpy(buf + label_at, label, strlen(label));
    int end = total;
    while (end > 0 && buf[end - 1] == ' ') end--;
    buf[end] = '\0';
    sb_puts(sb, buf);
    sb_putc(sb, '\n');
    free(buf);
}

int venn_draw(const Set *A, const Set *B, const Set *U, StrBuf *out)
{
    Set onlyA, common, onlyB, tmp, outside;
    Cell cells[3];
    Cell fora;
    char head[3][64];
    int rows = 1;

    set_init(&onlyA); set_init(&common); set_init(&onlyB);
    set_init(&tmp); set_init(&outside);

    if (set_difference(A, B, &onlyA) || set_intersection(A, B, &common) ||
        set_difference(B, A, &onlyB) || set_difference(U, A, &tmp) ||
        set_difference(&tmp, B, &outside)) {
        set_free(&onlyA); set_free(&common); set_free(&onlyB);
        set_free(&tmp); set_free(&outside);
        return -1;
    }
    set_free(&tmp);

    wrap_items(&onlyA, CW - 2, MAXLINES, &cells[0]);
    wrap_items(&common, CW - 2, MAXLINES, &cells[1]);
    wrap_items(&onlyB, CW - 2, MAXLINES, &cells[2]);
    wrap_items(&outside, 3 * CW, 2, &fora);

    snprintf(head[0], sizeof(head[0]), "somente A (%zu)", onlyA.n);
    snprintf(head[1], sizeof(head[1]), "A e B (%zu)", common.n);
    snprintf(head[2], sizeof(head[2]), "somente B (%zu)", onlyB.n);

    for (int k = 0; k < 3; k++) if (cells[k].n > rows) rows = cells[k].n;

    sb_puts(out, "Diagrama de Venn (cada elemento aparece em uma unica regiao)\n\n");
    bar(out, 0, 2 * CW + 2, "A", 2);
    bar(out, CW + 1, 3 * CW + 3, "B", CW + 3);
    rule(out);
    for (int k = 0; k < 3; k++) { sb_puts(out, "| "); pad(out, head[k], CW - 1); }
    sb_puts(out, "|\n");
    rule(out);
    for (int r = 0; r < rows; r++) {
        for (int k = 0; k < 3; k++) {
            sb_puts(out, "| ");
            pad(out, r < cells[k].n ? cells[k].line[r] : "", CW - 1);
        }
        sb_puts(out, "|\n");
    }
    rule(out);
    snprintf(head[0], sizeof(head[0]), "| Fora de A e B, dentro de U (%zu):", outside.n);
    pad(out, head[0], 3 * CW + 3);
    sb_puts(out, "|\n");
    for (int r = 0; r < fora.n; r++) {
        sb_puts(out, "| ");
        pad(out, fora.line[r], 3 * CW + 1);
        sb_puts(out, "|\n");
    }
    sb_putc(out, '+');
    for (int i = 0; i < 3 * CW + 2; i++) sb_putc(out, '-');
    sb_puts(out, "+\n");
    sb_printf(out, "Elementos comuns a A e B: %zu\n", common.n);

    for (int k = 0; k < 3; k++) cell_free(&cells[k]);
    cell_free(&fora);
    set_free(&onlyA); set_free(&common); set_free(&onlyB);
    set_free(&outside);
    return 0;
}
