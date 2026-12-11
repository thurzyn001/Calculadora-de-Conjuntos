/* expr.h - avaliador de expressoes f(x) */
#ifndef EXPR_H
#define EXPR_H

#include <stddef.h>

#define EXPR_OK      0
#define EXPR_SYNTAX  1   /* expressao mal formada */
#define EXPR_DOMAIN  2   /* f(x) indefinida (divisao por zero, raiz negativa...) */

/* Avalia expr com a variavel x. Operadores: + - * / ^ e parenteses.
   Funcoes: sqrt abs sin cos tan ln log exp floor ceil. Constantes: pi, e. */
int expr_eval(const char *expr, double x, double *out, char *err, size_t errsz);

#endif
