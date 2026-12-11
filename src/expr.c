/* expr.c - descida recursiva: expr -> termo -> potencia -> unario -> primario */
#include "expr.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *p;
    double      x;
    int         syntax_error;
    char        msg[160];
} Parser;

static double parse_expr(Parser *ps);

static void fail(Parser *ps, const char *m)
{
    if (!ps->syntax_error) {
        ps->syntax_error = 1;
        snprintf(ps->msg, sizeof(ps->msg), "%s", m);
    }
}

static void skip(Parser *ps)
{
    while (*ps->p == ' ' || *ps->p == '\t') ps->p++;
}

static double parse_number(Parser *ps)
{
    char buf[64];
    size_t n = 0;
    const char *p = ps->p;
    while ((isdigit((unsigned char)*p) || *p == '.') && n < sizeof(buf) - 1) buf[n++] = *p++;
    if ((*p == 'e' || *p == 'E') &&
        (isdigit((unsigned char)p[1]) ||
         ((p[1] == '+' || p[1] == '-') && isdigit((unsigned char)p[2])))) {
        buf[n++] = *p++;
        if (*p == '+' || *p == '-') buf[n++] = *p++;
        while (isdigit((unsigned char)*p) && n < sizeof(buf) - 1) buf[n++] = *p++;
    }
    buf[n] = '\0';
    char *end;
    double v = strtod(buf, &end);
    if (*end != '\0' || end == buf) { fail(ps, "numero malformado"); return 0; }
    ps->p = p;
    return v;
}

static double apply_func(Parser *ps, const char *name, double a)
{
    if (!strcmp(name, "sqrt"))  return sqrt(a);
    if (!strcmp(name, "abs"))   return fabs(a);
    if (!strcmp(name, "sin"))   return sin(a);
    if (!strcmp(name, "cos"))   return cos(a);
    if (!strcmp(name, "tan"))   return tan(a);
    if (!strcmp(name, "ln"))    return log(a);
    if (!strcmp(name, "log"))   return log10(a);
    if (!strcmp(name, "exp"))   return exp(a);
    if (!strcmp(name, "floor")) return floor(a);
    if (!strcmp(name, "ceil"))  return ceil(a);
    char m[100];
    snprintf(m, sizeof(m), "funcao desconhecida '%s'", name);
    fail(ps, m);
    return 0;
}

static double parse_primary(Parser *ps)
{
    skip(ps);
    char c = *ps->p;
    if (isdigit((unsigned char)c) || c == '.') return parse_number(ps);
    if (c == '(') {
        ps->p++;
        double v = parse_expr(ps);
        skip(ps);
        if (*ps->p != ')') { fail(ps, "parentese ')' esperado"); return 0; }
        ps->p++;
        return v;
    }
    if (isalpha((unsigned char)c)) {
        char name[16];
        size_t n = 0;
        while (isalpha((unsigned char)*ps->p) && n < sizeof(name) - 1)
            name[n++] = (char)tolower((unsigned char)*ps->p++);
        name[n] = '\0';
        if (isalpha((unsigned char)*ps->p)) { fail(ps, "identificador longo demais"); return 0; }
        skip(ps);
        if (*ps->p == '(') {
            ps->p++;
            double a = parse_expr(ps);
            skip(ps);
            if (*ps->p != ')') { fail(ps, "parentese ')' esperado"); return 0; }
            ps->p++;
            return apply_func(ps, name, a);
        }
        if (!strcmp(name, "x"))  return ps->x;
        if (!strcmp(name, "pi")) return 3.14159265358979323846;
        if (!strcmp(name, "e"))  return 2.71828182845904523536;
        char m[100];
        snprintf(m, sizeof(m), "identificador desconhecido '%s'", name);
        fail(ps, m);
        return 0;
    }
    if (c == '\0') fail(ps, "expressao incompleta");
    else {
        char m[80];
        snprintf(m, sizeof(m), "caractere inesperado '%c'", c);
        fail(ps, m);
    }
    return 0;
}

static double parse_unary(Parser *ps);

/* potencia: associativa a direita; o expoente aceita sinal (2^-1) */
static double parse_power(Parser *ps)
{
    double base = parse_primary(ps);
    skip(ps);
    if (*ps->p == '^') {
        ps->p++;
        double ex = parse_unary(ps);
        return pow(base, ex);
    }
    return base;
}

/* o sinal tem precedencia menor que a potencia: -x^2 = -(x^2) */
static double parse_unary(Parser *ps)
{
    skip(ps);
    if (*ps->p == '-') { ps->p++; return -parse_unary(ps); }
    if (*ps->p == '+') { ps->p++; return parse_unary(ps); }
    return parse_power(ps);
}

static double parse_term(Parser *ps)
{
    double v = parse_unary(ps);
    for (;;) {
        skip(ps);
        if (*ps->p == '*') { ps->p++; v *= parse_unary(ps); }
        else if (*ps->p == '/') { ps->p++; v /= parse_unary(ps); }
        else break;
    }
    return v;
}

static double parse_expr(Parser *ps)
{
    double v = parse_term(ps);
    for (;;) {
        skip(ps);
        if (*ps->p == '+') { ps->p++; v += parse_term(ps); }
        else if (*ps->p == '-') { ps->p++; v -= parse_term(ps); }
        else break;
    }
    return v;
}

int expr_eval(const char *expr, double x, double *out, char *err, size_t errsz)
{
    Parser ps;
    ps.p = expr;
    ps.x = x;
    ps.syntax_error = 0;
    ps.msg[0] = '\0';

    double v = parse_expr(&ps);
    skip(&ps);
    if (!ps.syntax_error && *ps.p != '\0') {
        if (isalnum((unsigned char)*ps.p) || *ps.p == '(')
            fail(&ps, "multiplicacao implicita nao suportada (use '*', ex.: 2*x)");
        else {
            char m[80];
            snprintf(m, sizeof(m), "caractere inesperado '%c'", *ps.p);
            fail(&ps, m);
        }
    }
    if (ps.syntax_error) {
        snprintf(err, errsz, "%s", ps.msg);
        return EXPR_SYNTAX;
    }
    if (!isfinite(v)) {
        snprintf(err, errsz, "f(x) indefinida para x = %.12g", x);
        return EXPR_DOMAIN;
    }
    *out = v;
    return EXPR_OK;
}
