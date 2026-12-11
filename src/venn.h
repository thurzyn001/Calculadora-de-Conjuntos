/* venn.h - diagrama de Venn em texto e deteccao de elementos comuns */
#ifndef VENN_H
#define VENN_H

#include "common.h"
#include "set.h"

/* Escreve o diagrama (A, B, regioes e complemento em U) em out.
   Retorna 0 em sucesso. */
int venn_draw(const Set *A, const Set *B, const Set *U, StrBuf *out);

#endif
