/* report.h - relatorio acumulado da sessao (alimenta as exportacoes) */
#ifndef REPORT_H
#define REPORT_H

#include <stddef.h>

typedef struct {
    char *title;
    char *body;        /* texto multilinha */
    char  stamp[20];   /* AAAA-MM-DD HH:MM:SS */
} ReportEntry;

typedef struct {
    ReportEntry *e;
    size_t       n;
    size_t       cap;
} Report;

void report_init(Report *r);
void report_free(Report *r);
void report_clear(Report *r);
int  report_add(Report *r, const char *title, const char *body);

#endif
