/* import.h - importacao de conjuntos a partir de arquivo TXT/CSV */
#ifndef IMPORT_H
#define IMPORT_H

#include <stddef.h>
#include "set.h"

/* Formatos aceitos:
     1) Chave-valor (uma linha por conjunto):
          A = {1, 2, alfa}
          B = 3, 4, beta
          U = {1, 2, 3, 4, alfa, beta, 5}      (opcional)
        Linhas vazias e linhas iniciadas por # sao ignoradas.
     2) Colunas CSV (separador ; ou ,): cabecalho A;B[;U] e um elemento por celula.
   Se U for omitido, U = A uniao B. Retorna 0 em sucesso. */
int import_sets(const char *path, Set *A, Set *B, Set *U, char *err, size_t errsz);

#endif
