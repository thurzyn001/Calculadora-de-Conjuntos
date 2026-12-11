/* input.h - leitura validada de entradas do usuario */
#ifndef INPUT_H
#define INPUT_H

#include <stddef.h>
#include "set.h"

typedef enum { IN_OK, IN_EMPTY, IN_INVALID, IN_EOF } InStatus;

/* Le uma linha: valida tamanho e UTF-8. Mensagens de erro ja sao exibidas
   (exceto IN_EMPTY, que o chamador decide como tratar). */
InStatus input_line(const char *prompt, char *buf, size_t n);
/* Repete ate haver texto nao vazio e valido. Retorna 0 em EOF. */
int  input_nonempty(const char *prompt, char *buf, size_t n);
/* Menu numerico entre min e max. Retorna -1 em EOF. */
int  input_menu(const char *prompt, int min, int max);
/* Le um conjunto (repete ate valido). Retorna 0 em EOF. */
int  input_set(const char *prompt, Set *out, int allow_empty);
/* Mensagem padrao de erro. */
void input_error(const char *fmt, ...);

#endif
