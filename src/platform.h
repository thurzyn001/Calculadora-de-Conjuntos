/* platform.h - camada de portabilidade (console UTF-8, leitura, diretorios) */
#ifndef PLATFORM_H
#define PLATFORM_H

#include <stddef.h>

/* Configura o console para UTF-8. */
void platform_init(void);
/* Le uma linha como UTF-8 sem o terminador.
   Retorno: 0 ok, 1 fim de entrada (EOF), 2 linha longa demais (descartada). */
int  platform_read_line(char *buf, size_t n);
/* Cria diretorio se nao existir. Retorna 0 em sucesso. */
int  platform_mkdir(const char *path);

/* Limpa a tela (apenas se a saida for um terminal). */
void platform_clear(void);
/* 1 se entrada e saida padrao sao terminais interativos. */
int  platform_interactive(void);
/* Espera ENTER (somente em modo interativo). */
void platform_pause(void);

#endif

