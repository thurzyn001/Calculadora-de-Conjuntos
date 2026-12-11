/* utf8.h - validacao e utilidades UTF-8 */
#ifndef UTF8_H
#define UTF8_H

#include <stddef.h>
#include <stdint.h>

/* Decodifica um codepoint. Retorna bytes consumidos, ou 0 se invalido/fim. */
int    utf8_decode(const char *s, uint32_t *cp);
/* 1 se a string inteira e UTF-8 estrito valido. */
int    utf8_valid(const char *s);
/* Numero de codepoints (assume string valida). */
size_t utf8_count(const char *s);
/* 1 se contem caractere de controle (C0, DEL, C1). */
int    utf8_has_control(const char *s);
/* Remove espacos ASCII das pontas (in place). */
void   utf8_trim(char *s);

#endif
