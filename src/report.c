/* report.c */
#include "report.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "common.h"

void report_init(Report *r)
{
    r->e = NULL;
    r->n = 0;
    r->cap = 0;
}

void report_clear(Report *r)
{
    for (size_t i = 0; i < r->n; i++) {
        free(r->e[i].title);
        free(r->e[i].body);
    }
    r->n = 0;
}

void report_free(Report *r)
{
    report_clear(r);
    free(r->e);
    report_init(r);
}

int report_add(Report *r, const char *title, const char *body)
{
    if (r->n == r->cap) {
        size_t nc = r->cap ? r->cap * 2 : 16;
        ReportEntry *p = (ReportEntry *)realloc(r->e, nc * sizeof(ReportEntry));
        if (!p) return -1;
        r->e = p;
        r->cap = nc;
    }
    ReportEntry *en = &r->e[r->n];
    en->title = str_dup(title);
    en->body = str_dup(body);
    if (!en->title || !en->body) { free(en->title); free(en->body); return -1; }
    time_t t = time(NULL);
    strftime(en->stamp, sizeof(en->stamp), "%Y-%m-%d %H:%M:%S", localtime(&t));
    r->n++;
    return 0;
}
