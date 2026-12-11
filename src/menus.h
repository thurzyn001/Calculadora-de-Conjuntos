/* menus.h - sessao e menus do terminal */
#ifndef MENUS_H
#define MENUS_H

#include "relation.h"
#include "report.h"
#include "set.h"

typedef struct {
    Set      A, B, U;
    int      defined;       /* conjuntos A, B e U definidos */
    Relation R;
    int      has_rel;
    Report   rep;
} Session;

void session_init(Session *s);
void session_free(Session *s);
void menu_main(Session *s);

#endif
