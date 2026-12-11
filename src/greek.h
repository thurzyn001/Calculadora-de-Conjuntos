/* greek.h - digitacao de letras gregas por nome */
#ifndef GREEK_H
#define GREEK_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    const char *pt;      /* nome em portugues: alfa */
    const char *en;      /* nome em ingles:    alpha */
    uint32_t    lower;   /* codepoint minusculo; maiuscula = lower - 0x20 */
} GreekLetter;

/* Quando 1, nomes gregos inteiros (alfa, beta, pi...) viram letras. */
extern int greek_auto;

const GreekLetter *greek_table(size_t *count);

/* Converte um elemento: "\alpha" ou "\alfa" sempre; "alfa" apenas se greek_auto.
   Retorna 0 ou -1 (nome desconhecido apos barra invertida). */
int  greek_convert_token(const char *in, char *out, size_t outsz, char *err, size_t errsz);
/* Converte todo o texto (conversor interativo): palavras e \nomes. */
void greek_convert_text(const char *in, char *out, size_t outsz);
/* Mostra e limpa as conversoes feitas desde a ultima chamada. */
void greek_print_notes(void);
void greek_clear_notes(void);

#endif
