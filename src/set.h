/* set.h - conjuntos finitos de elementos (numeros ou texto UTF-8) */
#ifndef SET_H
#define SET_H

#include <stddef.h>
#include "common.h"

typedef struct {
    char **v;       /* elementos (strings UTF-8 normalizadas, sem repeticao) */
    size_t n;
    size_t cap;
} Set;

/* ---- elementos ---- */
/* Valida e normaliza um elemento. Numeros viram forma canonica (1.0 -> 1).
   Retorna 0 em sucesso; em erro, escreve a mensagem em err. */
int  elem_normalize(const char *in, char *out, size_t outsz, char *err, size_t errsz);
/* 1 se o elemento e numerico; grava o valor em *v. */
int  elem_to_double(const char *s, double *v);
/* Ordem total: numeros (por valor) antes de textos (por codepoint). */
int  elem_cmp(const char *a, const char *b);

/* ---- ciclo de vida ---- */
void set_init(Set *s);
void set_free(Set *s);
int  set_clone(const Set *src, Set *dst);
/* 1 adicionado, 0 ja existia, -1 erro (memoria ou limite). */
int  set_add(Set *s, const char *elem);
int  set_has(const Set *s, const char *elem);

/* ---- entrada ---- */
/* Interpreta "{1, 2, alfa}" / "1 2 3" / "{}" . Retorna 0 em sucesso. */
int  set_parse(const char *line, Set *out, int allow_empty, unsigned *dups,
               char *err, size_t errsz);

/* ---- ordenacao e busca ---- */
/* Merge sort recursivo (estavel). desc != 0 para ordem decrescente. */
void set_sort(Set *s, int desc);
int  set_is_sorted(const Set *s);
/* Busca binaria (conjunto ordenado crescente). Retorna indice ou -1.
   steps recebe o numero de comparacoes. */
long set_bsearch(const Set *s, const char *elem, unsigned *steps);
/* Busca linear. Retorna indice ou -1. steps recebe as comparacoes. */
long set_lsearch(const Set *s, const char *elem, unsigned *steps);

/* ---- operacoes (resultado ordenado crescente) ---- */
int  set_union(const Set *a, const Set *b, Set *out);
int  set_intersection(const Set *a, const Set *b, Set *out);
int  set_difference(const Set *a, const Set *b, Set *out);
int  set_symdiff(const Set *a, const Set *b, Set *out);
/* Complementar de a em relacao ao universo u. */
int  set_complement(const Set *u, const Set *a, Set *out);
int  set_is_subset(const Set *a, const Set *b);     /* a contido em b */
int  set_equal(const Set *a, const Set *b);
int  set_disjoint(const Set *a, const Set *b);

/* ---- formatacao ---- */
void set_format(const Set *s, StrBuf *sb);           /* {a, b, c} */

#endif
