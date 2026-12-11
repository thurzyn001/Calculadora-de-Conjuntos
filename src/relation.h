/* relation.h - relacoes R em A x B, funcoes e suas classificacoes */
#ifndef RELATION_H
#define RELATION_H

#include "common.h"
#include "set.h"

typedef struct {
    char *a;
    char *b;
} Pair;

typedef struct {
    Pair  *p;
    size_t n;
    size_t cap;
} Relation;

typedef struct {
    int is_function;
    int injective;
    int surjective;
    int bijective;
} FuncInfo;

typedef struct {
    int reflexive, irreflexive, symmetric, antisymmetric, transitive;
    int equivalence, partial_order;
} RelProps;

void rel_init(Relation *r);
void rel_free(Relation *r);
void rel_clear(Relation *r);
/* 1 adicionado, 0 duplicado, -1 erro/limite. */
int  rel_add(Relation *r, const char *a, const char *b);
int  rel_has(const Relation *r, const char *a, const char *b);
/* Interpreta "(1,a) (2,b)" ou "{(1,a),(2,b)}". Retorna 0 em sucesso. */
int  rel_parse(const char *line, Relation *out, char *err, size_t errsz);
void rel_format(const Relation *r, StrBuf *sb);

/* Gera a funcao y = f(x) a partir de uma expressao aplicada a cada a em A.
   Pontos onde f e indefinida sao omitidos e descritos em notes. */
int  rel_from_expr(const char *expr, const Set *A, Relation *out,
                   StrBuf *notes, char *err, size_t errsz);

/* Dominio, imagem, inversa. */
int  rel_domain(const Relation *r, Set *out);
int  rel_image(const Relation *r, Set *out);
int  rel_inverse(const Relation *r, Relation *out);

/* Classifica R como funcao A -> B (injetora, sobrejetora, bijetora).
   A explicacao detalhada (com contra-exemplos) e escrita em why. */
void rel_classify(const Relation *r, const Set *A, const Set *B,
                  FuncInfo *fi, StrBuf *why);

/* Propriedades de R em A (R contida em A x A). Retorna 0 se aplicavel. */
int  rel_properties(const Relation *r, const Set *A, RelProps *pr, StrBuf *why);
/* Classes de equivalencia (supoe R relacao de equivalencia em A). */
void rel_classes(const Relation *r, const Set *A, StrBuf *out);

#endif
