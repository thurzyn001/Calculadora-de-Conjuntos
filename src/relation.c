/* relation.c */
#include "relation.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "expr.h"
#include "utf8.h"

void rel_init(Relation *r)
{
    r->p = NULL;
    r->n = 0;
    r->cap = 0;
}

void rel_free(Relation *r)
{
    for (size_t i = 0; i < r->n; i++) { free(r->p[i].a); free(r->p[i].b); }
    free(r->p);
    rel_init(r);
}

void rel_clear(Relation *r) { rel_free(r); }

int rel_has(const Relation *r, const char *a, const char *b)
{
    for (size_t i = 0; i < r->n; i++)
        if (!strcmp(r->p[i].a, a) && !strcmp(r->p[i].b, b)) return 1;
    return 0;
}

int rel_add(Relation *r, const char *a, const char *b)
{
    if (rel_has(r, a, b)) return 0;
    if (r->n >= REL_MAX) return -1;
    if (r->n == r->cap) {
        size_t nc = r->cap ? r->cap * 2 : 16;
        Pair *p = (Pair *)realloc(r->p, nc * sizeof(Pair));
        if (!p) return -1;
        r->p = p;
        r->cap = nc;
    }
    char *ca = str_dup(a), *cb = str_dup(b);
    if (!ca || !cb) { free(ca); free(cb); return -1; }
    r->p[r->n].a = ca;
    r->p[r->n].b = cb;
    r->n++;
    return 1;
}

int rel_parse(const char *line, Relation *out, char *err, size_t errsz)
{
    char buf[INPUT_MAX];
    char na[ELEM_MAX_BYTES + 8], nb[ELEM_MAX_BYTES + 8], msg[200];
    rel_init(out);

    if (strlen(line) >= sizeof(buf)) { snprintf(err, errsz, "entrada longa demais"); return -1; }
    strcpy(buf, line);
    utf8_trim(buf);
    if (!utf8_valid(buf)) {
        snprintf(err, errsz, "a entrada contem bytes que nao sao UTF-8 valido");
        return -1;
    }
    size_t len = strlen(buf);
    if (len && buf[0] == '{') {
        if (buf[len - 1] != '}') { snprintf(err, errsz, "chave '{' sem fechamento '}'"); return -1; }
        buf[len - 1] = '\0';
        memmove(buf, buf + 1, len - 1);
    } else if (len && buf[len - 1] == '}') {
        snprintf(err, errsz, "chave '}' sem abertura '{'");
        return -1;
    }

    char *p = buf;
    size_t idx = 0;
    for (;;) {
        while (*p == ' ' || *p == '\t' || *p == ',' || *p == ';') p++;
        if (!*p) break;
        idx++;
        if (*p != '(') {
            snprintf(err, errsz, "par %zu: esperado '(' mas encontrado '%.10s'", idx, p);
            goto fail;
        }
        char *start = p + 1;
        char *close = strchr(start, ')');
        if (!close) { snprintf(err, errsz, "par %zu: falta ')'", idx); goto fail; }
        char *comma = memchr(start, ',', (size_t)(close - start));
        if (!comma) { snprintf(err, errsz, "par %zu: falta a virgula entre os componentes", idx); goto fail; }
        *comma = '\0';
        *close = '\0';
        if (strchr(comma + 1, ',')) {
            snprintf(err, errsz, "par %zu: mais de dois componentes (um par tem exatamente dois)", idx);
            goto fail;
        }
        utf8_trim(start);
        utf8_trim(comma + 1);
        if (elem_normalize(start, na, sizeof(na), msg, sizeof(msg)) != 0) {
            snprintf(err, errsz, "par %zu, primeiro componente: %s", idx, msg);
            goto fail;
        }
        if (elem_normalize(comma + 1, nb, sizeof(nb), msg, sizeof(msg)) != 0) {
            snprintf(err, errsz, "par %zu, segundo componente: %s", idx, msg);
            goto fail;
        }
        if (rel_add(out, na, nb) < 0) {
            snprintf(err, errsz, "limite de %d pares excedido", REL_MAX);
            goto fail;
        }
        p = close + 1;
    }
    if (out->n == 0) {
        snprintf(err, errsz, "nenhum par informado");
        goto fail;
    }
    return 0;
fail:
    rel_free(out);
    return -1;
}

void rel_format(const Relation *r, StrBuf *sb)
{
    sb_putc(sb, '{');
    for (size_t i = 0; i < r->n; i++) {
        if (i) sb_puts(sb, ", ");
        sb_printf(sb, "(%s, %s)", r->p[i].a, r->p[i].b);
    }
    sb_putc(sb, '}');
}

int rel_from_expr(const char *expr, const Set *A, Relation *out,
                  StrBuf *notes, char *err, size_t errsz)
{
    double v, x;
    char msg[200], buf[64];
    int rc;

    rel_init(out);
    rc = expr_eval(expr, 1.0, &v, msg, sizeof(msg));
    if (rc == EXPR_SYNTAX) {
        snprintf(err, errsz, "expressao invalida: %s", msg);
        return -1;
    }
    for (size_t i = 0; i < A->n; i++) {
        if (!elem_to_double(A->v[i], &x)) {
            snprintf(err, errsz, "o elemento '%s' de A nao e numerico; expressoes exigem A numerico", A->v[i]);
            rel_free(out);
            return -1;
        }
        rc = expr_eval(expr, x, &v, msg, sizeof(msg));
        if (rc == EXPR_DOMAIN) {
            sb_printf(notes, "  f(%s) indefinida (fora do dominio da expressao)\n", A->v[i]);
            continue;
        }
        if (rc != EXPR_OK) {
            snprintf(err, errsz, "%s", msg);
            rel_free(out);
            return -1;
        }
        if (fabs(v) < 1e-12) v = 0.0;
        snprintf(buf, sizeof(buf), "%.12g", v);
        if (rel_add(out, A->v[i], buf) < 0) {
            snprintf(err, errsz, "limite de pares excedido");
            rel_free(out);
            return -1;
        }
    }
    return 0;
}

int rel_domain(const Relation *r, Set *out)
{
    set_init(out);
    for (size_t i = 0; i < r->n; i++)
        if (set_add(out, r->p[i].a) < 0) { set_free(out); return -1; }
    set_sort(out, 0);
    return 0;
}

int rel_image(const Relation *r, Set *out)
{
    set_init(out);
    for (size_t i = 0; i < r->n; i++)
        if (set_add(out, r->p[i].b) < 0) { set_free(out); return -1; }
    set_sort(out, 0);
    return 0;
}

int rel_inverse(const Relation *r, Relation *out)
{
    rel_init(out);
    for (size_t i = 0; i < r->n; i++)
        if (rel_add(out, r->p[i].b, r->p[i].a) < 0) { rel_free(out); return -1; }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Classificacao de funcoes                                            */
/* ------------------------------------------------------------------ */

void rel_classify(const Relation *r, const Set *A, const Set *B,
                  FuncInfo *fi, StrBuf *why)
{
    int shown = 0;
    memset(fi, 0, sizeof(*fi));
    fi->is_function = 1;

    /* 1. todos os pares devem estar em A x B */
    for (size_t i = 0; i < r->n; i++) {
        int ina = set_has(A, r->p[i].a), inb = set_has(B, r->p[i].b);
        if (!ina || !inb) {
            fi->is_function = 0;
            if (shown++ < 5)
                sb_printf(why, "  Par (%s, %s) fora de A x B: %s nao pertence a %s.\n",
                          r->p[i].a, r->p[i].b,
                          !ina ? r->p[i].a : r->p[i].b, !ina ? "A" : "B");
        }
    }
    /* 2. cada elemento de A tem exatamente uma imagem */
    shown = 0;
    for (size_t i = 0; i < A->n; i++) {
        size_t cnt = 0;
        const char *first = NULL, *second = NULL;
        for (size_t j = 0; j < r->n; j++) {
            if (!strcmp(r->p[j].a, A->v[i])) {
                if (cnt == 0) first = r->p[j].b;
                else if (cnt == 1) second = r->p[j].b;
                cnt++;
            }
        }
        if (cnt == 0) {
            fi->is_function = 0;
            if (shown++ < 5)
                sb_printf(why, "  O elemento %s de A nao possui imagem.\n", A->v[i]);
        } else if (cnt > 1) {
            fi->is_function = 0;
            if (shown++ < 5)
                sb_printf(why, "  O elemento %s de A possui mais de uma imagem (%s e %s).\n",
                          A->v[i], first, second);
        }
    }
    if (!fi->is_function) {
        sb_puts(why, "  Logo, R nao e funcao de A em B.\n");
        return;
    }
    sb_puts(why, "  Cada elemento de A possui exatamente uma imagem em B: R e funcao.\n");

    /* injetora: imagens distintas para elementos distintos */
    fi->injective = 1;
    for (size_t i = 0; i < r->n && fi->injective; i++)
        for (size_t j = i + 1; j < r->n; j++)
            if (!strcmp(r->p[i].b, r->p[j].b)) {
                fi->injective = 0;
                sb_printf(why, "  Nao injetora: f(%s) = f(%s) = %s com %s diferente de %s.\n",
                          r->p[i].a, r->p[j].a, r->p[i].b, r->p[i].a, r->p[j].a);
                break;
            }
    if (fi->injective)
        sb_puts(why, "  Injetora: elementos distintos de A tem imagens distintas.\n");

    /* sobrejetora: toda imagem de B e atingida */
    fi->surjective = 1;
    for (size_t i = 0; i < B->n; i++) {
        int hit = 0;
        for (size_t j = 0; j < r->n && !hit; j++)
            if (!strcmp(r->p[j].b, B->v[i])) hit = 1;
        if (!hit) {
            fi->surjective = 0;
            sb_printf(why, "  Nao sobrejetora: %s em B nao e imagem de nenhum elemento de A.\n", B->v[i]);
            break;
        }
    }
    if (fi->surjective)
        sb_puts(why, "  Sobrejetora: o conjunto imagem e igual ao contradominio B.\n");

    fi->bijective = fi->injective && fi->surjective;
    if (fi->bijective)
        sb_puts(why, "  Bijetora: injetora e sobrejetora; admite funcao inversa.\n");
}

/* ------------------------------------------------------------------ */
/* Propriedades de relacoes                                            */
/* ------------------------------------------------------------------ */

int rel_properties(const Relation *r, const Set *A, RelProps *pr, StrBuf *why)
{
    memset(pr, 0, sizeof(*pr));
    for (size_t i = 0; i < r->n; i++) {
        if (!set_has(A, r->p[i].a) || !set_has(A, r->p[i].b)) {
            sb_printf(why, "  Nao aplicavel: o par (%s, %s) nao pertence a A x A.\n",
                      r->p[i].a, r->p[i].b);
            return -1;
        }
    }
    if (r->n > REL_TRANS_MAX) {
        sb_printf(why, "  Relacao com mais de %d pares: teste de transitividade omitido por custo.\n",
                  REL_TRANS_MAX);
        return -1;
    }

    pr->reflexive = 1;
    for (size_t i = 0; i < A->n; i++)
        if (!rel_has(r, A->v[i], A->v[i])) {
            pr->reflexive = 0;
            sb_printf(why, "  Nao reflexiva: falta (%s, %s).\n", A->v[i], A->v[i]);
            break;
        }
    pr->irreflexive = 1;
    for (size_t i = 0; i < A->n; i++)
        if (rel_has(r, A->v[i], A->v[i])) { pr->irreflexive = 0; break; }

    pr->symmetric = 1;
    for (size_t i = 0; i < r->n; i++)
        if (!rel_has(r, r->p[i].b, r->p[i].a)) {
            pr->symmetric = 0;
            sb_printf(why, "  Nao simetrica: (%s, %s) esta em R mas (%s, %s) nao.\n",
                      r->p[i].a, r->p[i].b, r->p[i].b, r->p[i].a);
            break;
        }

    pr->antisymmetric = 1;
    for (size_t i = 0; i < r->n; i++)
        if (strcmp(r->p[i].a, r->p[i].b) != 0 && rel_has(r, r->p[i].b, r->p[i].a)) {
            pr->antisymmetric = 0;
            sb_printf(why, "  Nao antissimetrica: (%s, %s) e (%s, %s) estao em R com %s diferente de %s.\n",
                      r->p[i].a, r->p[i].b, r->p[i].b, r->p[i].a, r->p[i].a, r->p[i].b);
            break;
        }

    pr->transitive = 1;
    for (size_t i = 0; i < r->n && pr->transitive; i++)
        for (size_t j = 0; j < r->n; j++)
            if (!strcmp(r->p[i].b, r->p[j].a) && !rel_has(r, r->p[i].a, r->p[j].b)) {
                pr->transitive = 0;
                sb_printf(why, "  Nao transitiva: (%s, %s) e (%s, %s) estao em R mas (%s, %s) nao.\n",
                          r->p[i].a, r->p[i].b, r->p[j].a, r->p[j].b, r->p[i].a, r->p[j].b);
                break;
            }

    pr->equivalence = pr->reflexive && pr->symmetric && pr->transitive;
    pr->partial_order = pr->reflexive && pr->antisymmetric && pr->transitive;
    return 0;
}

void rel_classes(const Relation *r, const Set *A, StrBuf *out)
{
    char *seen = (char *)calloc(A->n ? A->n : 1, 1);
    if (!seen) return;
    for (size_t i = 0; i < A->n; i++) {
        if (seen[i]) continue;
        sb_printf(out, "  [%s] = {", A->v[i]);
        int first = 1;
        for (size_t j = 0; j < A->n; j++) {
            if (rel_has(r, A->v[i], A->v[j])) {
                seen[j] = 1;
                sb_printf(out, "%s%s", first ? "" : ", ", A->v[j]);
                first = 0;
            }
        }
        sb_puts(out, "}\n");
    }
    free(seen);
}
