/* test_main.c - testes unitarios sem dependencias externas */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "export.h"
#include "expr.h"
#include "greek.h"
#include "import.h"
#include "relation.h"
#include "report.h"
#include "set.h"
#include "utf8.h"
#include "venn.h"

static int g_run = 0, g_fail = 0;

#define CHECK(cond) do { g_run++; if (!(cond)) { g_fail++; \
    printf("  FALHA %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

static Set mk(const char *line)
{
    Set s;
    char err[200];
    if (set_parse(line, &s, 1, NULL, err, sizeof(err)) != 0) {
        printf("  erro de teste ao interpretar '%s': %s\n", line, err);
        set_init(&s);
    }
    return s;
}

static int is(const Set *s, const char *expected)
{
    StrBuf sb;
    sb_init(&sb);
    set_format(s, &sb);
    int r = strcmp(sb.s, expected) == 0;
    if (!r) printf("    obtido %s, esperado %s\n", sb.s, expected);
    sb_free(&sb);
    return r;
}

static void test_utf8(void)
{
    puts("utf8");
    CHECK(utf8_valid("abc"));
    CHECK(utf8_valid("\xCE\xB1\xCE\xB2"));          /* alfa beta */
    CHECK(!utf8_valid("\xC0\xAF"));                  /* overlong */
    CHECK(!utf8_valid("\xFF"));
    CHECK(!utf8_valid("\xED\xA0\x80"));              /* surrogate */
    CHECK(!utf8_valid("\xE2\x82"));                  /* truncado */
    CHECK(utf8_count("\xCE\xB1\xCE\xB2z") == 3);
    CHECK(utf8_has_control("a\tb"));
    char t[] = "  ab  ";
    utf8_trim(t);
    CHECK(strcmp(t, "ab") == 0);
}

static void test_parse(void)
{
    puts("parse");
    Set s; char err[200]; unsigned d;
    CHECK(set_parse("{1, 2, 3}", &s, 0, &d, err, sizeof err) == 0 && s.n == 3); set_free(&s);
    CHECK(set_parse("1 2 3 2", &s, 0, &d, err, sizeof err) == 0 && s.n == 3 && d == 1); set_free(&s);
    CHECK(set_parse("1.0, 1, 01", &s, 0, &d, err, sizeof err) == 0 && s.n == 1); set_free(&s);
    CHECK(set_parse("{\xCE\xB1, \xCE\xB2, \xCF\x80}", &s, 0, &d, err, sizeof err) == 0 && s.n == 3); set_free(&s);
    CHECK(set_parse("{}", &s, 1, &d, err, sizeof err) == 0 && s.n == 0); set_free(&s);
    CHECK(set_parse("{}", &s, 0, &d, err, sizeof err) != 0);
    CHECK(set_parse("", &s, 1, &d, err, sizeof err) != 0);
    CHECK(set_parse("1,,2", &s, 0, &d, err, sizeof err) != 0);
    CHECK(set_parse("1,2,", &s, 0, &d, err, sizeof err) != 0);
    CHECK(set_parse("{1,2", &s, 0, &d, err, sizeof err) != 0);
    CHECK(set_parse("1,2}", &s, 0, &d, err, sizeof err) != 0);
    CHECK(set_parse("a b, c", &s, 0, &d, err, sizeof err) != 0);
    CHECK(set_parse("1 \xFF 2", &s, 0, &d, err, sizeof err) != 0);
    CHECK(set_parse("{(1)}", &s, 0, &d, err, sizeof err) != 0);
}

static void test_sort_search(void)
{
    puts("sort/search");
    Set s = mk("10, 2, \xCE\xB2, 1.5, \xCE\xB1, -3, abc, 7");
    set_sort(&s, 0);
    CHECK(is(&s, "{-3, 1.5, 2, 7, 10, abc, \xCE\xB1, \xCE\xB2}"));
    CHECK(set_is_sorted(&s));
    unsigned st;
    CHECK(set_bsearch(&s, "7", &st) == 3);
    CHECK(set_bsearch(&s, "\xCE\xB2", &st) == 7);
    CHECK(set_bsearch(&s, "99", &st) == -1);
    CHECK(set_lsearch(&s, "abc", &st) == 5 && st == 6);
    set_sort(&s, 1);
    CHECK(is(&s, "{\xCE\xB2, \xCE\xB1, abc, 10, 7, 2, 1.5, -3}"));
    set_free(&s);

    /* conjunto grande pseudo-aleatorio */
    Set big;
    set_init(&big);
    srand(42);
    for (int i = 0; i < 1500; i++) {
        char b[24];
        snprintf(b, sizeof b, "%d", rand() % 100000);
        set_add(&big, b);
    }
    set_sort(&big, 0);
    CHECK(set_is_sorted(&big));
    int found = 1;
    for (size_t i = 0; i < big.n; i++)
        if (set_bsearch(&big, big.v[i], NULL) != (long)i) found = 0;
    CHECK(found);
    set_free(&big);

    Set e;
    set_init(&e);
    set_sort(&e, 0);
    CHECK(set_bsearch(&e, "1", NULL) == -1);
}

static void test_ops(void)
{
    puts("operacoes");
    Set A = mk("1, 2, 3, \xCE\xB1"), B = mk("3, 4, \xCE\xB1, \xCE\xB2"), U = mk("1, 2, 3, 4, 5, \xCE\xB1, \xCE\xB2");
    Set r;
    set_union(&A, &B, &r);        CHECK(is(&r, "{1, 2, 3, 4, \xCE\xB1, \xCE\xB2}")); set_free(&r);
    set_intersection(&A, &B, &r); CHECK(is(&r, "{3, \xCE\xB1}")); set_free(&r);
    set_difference(&A, &B, &r);   CHECK(is(&r, "{1, 2}")); set_free(&r);
    set_difference(&B, &A, &r);   CHECK(is(&r, "{4, \xCE\xB2}")); set_free(&r);
    set_symdiff(&A, &B, &r);      CHECK(is(&r, "{1, 2, 4, \xCE\xB2}")); set_free(&r);
    set_complement(&U, &A, &r);   CHECK(is(&r, "{4, 5, \xCE\xB2}")); set_free(&r);
    CHECK(!set_is_subset(&A, &B));
    CHECK(set_is_subset(&A, &U));
    CHECK(!set_disjoint(&A, &B));
    Set C = mk("{}");
    CHECK(set_is_subset(&C, &A));
    CHECK(set_disjoint(&C, &A));
    set_union(&A, &C, &r); CHECK(set_equal(&r, &A)); set_free(&r);
    Set A2 = mk("\xCE\xB1, 3, 2, 1");
    CHECK(set_equal(&A, &A2));
    set_free(&A); set_free(&B); set_free(&U); set_free(&C); set_free(&A2);
}

static void test_expr(void)
{
    puts("expressoes");
    double v; char err[200];
    CHECK(expr_eval("2*x+1", 3, &v, err, sizeof err) == EXPR_OK && fabs(v - 7) < 1e-9);
    CHECK(expr_eval("x^2", -3, &v, err, sizeof err) == EXPR_OK && fabs(v - 9) < 1e-9);
    CHECK(expr_eval("-x^2", 3, &v, err, sizeof err) == EXPR_OK && fabs(v + 9) < 1e-9);
    CHECK(expr_eval("2^3^2", 0, &v, err, sizeof err) == EXPR_OK && fabs(v - 512) < 1e-9);
    CHECK(expr_eval("(x+1)*(x-1)", 4, &v, err, sizeof err) == EXPR_OK && fabs(v - 15) < 1e-9);
    CHECK(expr_eval("sqrt(x)", 16, &v, err, sizeof err) == EXPR_OK && fabs(v - 4) < 1e-9);
    CHECK(expr_eval("cos(pi)", 0, &v, err, sizeof err) == EXPR_OK && fabs(v + 1) < 1e-9);
    CHECK(expr_eval("1/x", 0, &v, err, sizeof err) == EXPR_DOMAIN);
    CHECK(expr_eval("sqrt(x)", -1, &v, err, sizeof err) == EXPR_DOMAIN);
    CHECK(expr_eval("2x", 1, &v, err, sizeof err) == EXPR_SYNTAX);
    CHECK(expr_eval("(1+2", 1, &v, err, sizeof err) == EXPR_SYNTAX);
    CHECK(expr_eval("", 1, &v, err, sizeof err) == EXPR_SYNTAX);
    CHECK(expr_eval("foo(1)", 1, &v, err, sizeof err) == EXPR_SYNTAX);
    CHECK(expr_eval("1 + * 2", 1, &v, err, sizeof err) == EXPR_SYNTAX);
}

static void classify(const char *a, const char *b, const char *pairs, FuncInfo *fi)
{
    Set A = mk(a), B = mk(b);
    Relation R; char err[200]; StrBuf why;
    sb_init(&why);
    if (rel_parse(pairs, &R, err, sizeof err) != 0) { printf("  parse: %s\n", err); memset(fi, 0, sizeof *fi); }
    else { rel_classify(&R, &A, &B, fi, &why); rel_free(&R); }
    sb_free(&why);
    set_free(&A); set_free(&B);
}

static void test_functions(void)
{
    puts("funcoes");
    FuncInfo f;
    classify("1,2,3", "a,b,c", "(1,a)(2,b)(3,c)", &f);
    CHECK(f.is_function && f.injective && f.surjective && f.bijective);
    classify("1,2", "a,b,c", "(1,a)(2,b)", &f);
    CHECK(f.is_function && f.injective && !f.surjective && !f.bijective);
    classify("1,2,3", "a,b", "(1,a)(2,b)(3,a)", &f);
    CHECK(f.is_function && !f.injective && f.surjective && !f.bijective);
    classify("1,2,3", "a,b,c", "(1,a)(2,a)(3,a)", &f);
    CHECK(f.is_function && !f.injective && !f.surjective);
    classify("1,2,3", "a,b,c", "(1,a)(2,b)", &f);
    CHECK(!f.is_function);                           /* 3 sem imagem */
    classify("1,2", "a,b,c", "(1,a)(1,b)(2,c)", &f);
    CHECK(!f.is_function);                           /* 1 com duas imagens */
    classify("1,2", "a,b", "(1,a)(2,z)", &f);
    CHECK(!f.is_function);                           /* z fora de B */
    classify("\xCE\xB1,\xCE\xB2", "1,2", "(\xCE\xB1,1)(\xCE\xB2,2)", &f);
    CHECK(f.bijective);

    /* por expressao */
    Set A = mk("-2,-1,0,1,2"); Relation R; StrBuf notes; char err[200];
    sb_init(&notes);
    CHECK(rel_from_expr("x^2", &A, &R, &notes, err, sizeof err) == 0 && R.n == 5);
    Set B = mk("0,1,4"); StrBuf why; sb_init(&why);
    rel_classify(&R, &A, &B, &f, &why);
    CHECK(f.is_function && !f.injective && f.surjective);
    rel_free(&R); sb_free(&why);
    CHECK(rel_from_expr("1/x", &A, &R, &notes, err, sizeof err) == 0 && R.n == 4 && notes.len > 0);
    rel_free(&R);
    CHECK(rel_from_expr("2x", &A, &R, &notes, err, sizeof err) != 0);
    Set T = mk("a, b");
    CHECK(rel_from_expr("x", &T, &R, &notes, err, sizeof err) != 0);
    set_free(&A); set_free(&B); set_free(&T); sb_free(&notes);
}

static void test_relations(void)
{
    puts("relacoes");
    Set A = mk("1,2,3"); Relation R; char err[200]; StrBuf why; RelProps p;
    sb_init(&why);
    CHECK(rel_parse("{(1,1),(2,2),(3,3),(1,2),(2,1),(2,3),(3,2)}", &R, err, sizeof err) == 0);
    CHECK(rel_properties(&R, &A, &p, &why) == 0);
    CHECK(p.reflexive && p.symmetric && !p.antisymmetric && !p.transitive && !p.equivalence);
    rel_free(&R);
    CHECK(rel_parse("(1,1)(2,2)(3,3)(1,2)(2,1)(1,3)(3,1)(2,3)(3,2)", &R, err, sizeof err) == 0);
    rel_properties(&R, &A, &p, &why);
    CHECK(p.equivalence);
    rel_free(&R);
    CHECK(rel_parse("(1,1)(2,2)(3,3)(1,2)(2,3)(1,3)", &R, err, sizeof err) == 0);
    rel_properties(&R, &A, &p, &why);
    CHECK(p.partial_order && !p.equivalence);
    rel_free(&R);
    CHECK(rel_parse("(1,9)", &R, err, sizeof err) == 0);
    CHECK(rel_properties(&R, &A, &p, &why) != 0);
    rel_free(&R);
    CHECK(rel_parse("", &R, err, sizeof err) != 0);
    CHECK(rel_parse("(1,2", &R, err, sizeof err) != 0);
    CHECK(rel_parse("(1 2)", &R, err, sizeof err) != 0);
    CHECK(rel_parse("(1,2,3)", &R, err, sizeof err) != 0);
    CHECK(rel_parse("1,2", &R, err, sizeof err) != 0);
    CHECK(rel_parse("(1,)", &R, err, sizeof err) != 0);
    sb_free(&why); set_free(&A);
}

static long file_size(const char *p)
{
    FILE *f = fopen(p, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fclose(f);
    return n;
}

static void test_export(void)
{
    puts("exportacao");
    Report rp;
    report_init(&rp);
    report_add(&rp, "Uniao", "A uniao B = {1, 2, \xCE\xB1, \xCE\xB2}\nCardinalidade: 4");
    report_add(&rp, "Teste \"aspas\" <&>", "=cmd, linha longa ");
    for (int i = 0; i < 80; i++) report_add(&rp, "Linha", "x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x x");
    for (int f = 0; f < FMT_COUNT; f++) {
        char path[128];
        snprintf(path, sizeof path, "tests/out_test.%s", export_extension((ExportFormat)f));
        CHECK(export_write((ExportFormat)f, &rp, "A = {1}\nB = {2}", path) == 0);
        CHECK(file_size(path) > 100);
        if (f == FMT_PDF) {
            FILE *fp = fopen(path, "rb");
            char head[8] = {0};
            if (fp) { fread(head, 1, 5, fp); fclose(fp); }
            CHECK(strncmp(head, "%PDF-", 5) == 0);
        } else if (f == FMT_XLSX) {
            FILE *fp = fopen(path, "rb");
            unsigned char head[4] = {0};
            if (fp) { fread(head, 1, 4, fp); fclose(fp); }
            CHECK(head[0] == 'P' && head[1] == 'K' && head[2] == 3 && head[3] == 4);
        }
        remove(path);
    }
    report_free(&rp);
}

static void test_greek(void)
{
    puts("grego");
    char out[128], err[128];
    greek_auto = 1;
    CHECK(greek_convert_token("alfa", out, sizeof out, err, sizeof err) == 0 && strcmp(out, "\xCE\xB1") == 0);
    CHECK(greek_convert_token("alpha", out, sizeof out, err, sizeof err) == 0 && strcmp(out, "\xCE\xB1") == 0);
    CHECK(greek_convert_token("Alfa", out, sizeof out, err, sizeof err) == 0 && strcmp(out, "\xCE\x91") == 0);
    CHECK(greek_convert_token("pi", out, sizeof out, err, sizeof err) == 0 && strcmp(out, "\xCF\x80") == 0);
    CHECK(greek_convert_token("\\beta", out, sizeof out, err, sizeof err) == 0 && strcmp(out, "\xCE\xB2") == 0);
    CHECK(greek_convert_token("\\Omega1", out, sizeof out, err, sizeof err) == 0 && strcmp(out, "\xCE\xA9" "1") == 0);
    CHECK(greek_convert_token("ALFA", out, sizeof out, err, sizeof err) == 0 && strcmp(out, "ALFA") == 0);
    CHECK(greek_convert_token("\\inexistente", out, sizeof out, err, sizeof err) != 0);
    CHECK(greek_convert_token("\\", out, sizeof out, err, sizeof err) != 0);

    greek_auto = 0;
    CHECK(greek_convert_token("alfa", out, sizeof out, err, sizeof err) == 0 && strcmp(out, "alfa") == 0);
    CHECK(greek_convert_token("\\alfa", out, sizeof out, err, sizeof err) == 0 && strcmp(out, "\xCE\xB1") == 0);
    greek_auto = 1;

    greek_convert_text("alfa, beta, \\pi, x", out, sizeof out);
    CHECK(strcmp(out, "\xCE\xB1, \xCE\xB2, \xCF\x80, x") == 0);

    Set s = mk("1, 2, 3, 4, pi");
    CHECK(set_has(&s, "\xCF\x80") && s.n == 5);
    set_free(&s);
}

static void test_venn(void)
{
    puts("venn");
    Set A = mk("1, 2, 3, 4, pi");
    Set B = mk("alfa, beta, gama, 4, pi");
    Set U;
    set_union(&A, &B, &U);
    StrBuf sb;
    sb_init(&sb);
    CHECK(venn_draw(&A, &B, &U, &sb) == 0);
    CHECK(strstr(sb.s, "somente A (3)") != NULL);
    CHECK(strstr(sb.s, "A e B (2)") != NULL);
    CHECK(strstr(sb.s, "somente B (3)") != NULL);
    CHECK(strstr(sb.s, "Elementos comuns a A e B: 2") != NULL);
    CHECK(strstr(sb.s, "dentro de U (0)") != NULL);
    sb_free(&sb);
    set_free(&A); set_free(&B); set_free(&U);
}

static void write_tmp(const char *path, const char *data)
{
    FILE *f = fopen(path, "wb");
    if (f) { fputs(data, f); fclose(f); }
}

static void test_import(void)
{
    puts("importacao");
    Set A, B, U;
    char err[256];
    const char *p_txt = "tests/tmp_sets.txt";
    const char *p_csv = "tests/tmp_sets.csv";
    const char *p_bad = "tests/tmp_bad.txt";

    write_tmp(p_txt, "# exemplo\nA = {1, 2, 3, 4, pi}\nB = alfa, beta, gama, 4, pi\n");
    CHECK(import_sets(p_txt, &A, &B, &U, err, sizeof err) == 0);
    CHECK(A.n == 5 && B.n == 5 && U.n == 8 && set_has(&U, "\xCF\x80") && set_has(&U, "\xCE\xB1"));
    set_free(&A); set_free(&B); set_free(&U);

    write_tmp(p_csv, "\xEF\xBB\xBF" "A;B;U\n1;4;1\n2;pi;2\n;;4\n;;pi\n;;9\n");
    CHECK(import_sets(p_csv, &A, &B, &U, err, sizeof err) == 0);
    CHECK(A.n == 2 && B.n == 2 && U.n == 5 && set_has(&U, "9") && set_has(&U, "\xCF\x80"));
    set_free(&A); set_free(&B); set_free(&U);

    write_tmp(p_bad, "A = {1, 2}\nB = {3}\nU = {1, 2}\n");
    CHECK(import_sets(p_bad, &A, &B, &U, err, sizeof err) != 0);

    write_tmp(p_bad, "A = {1, 2}\n");
    CHECK(import_sets(p_bad, &A, &B, &U, err, sizeof err) != 0);

    CHECK(import_sets("tests/nao_existe.txt", &A, &B, &U, err, sizeof err) != 0);

    remove(p_txt); remove(p_csv); remove(p_bad);
}

int main(void)
{
    test_utf8();
    test_parse();
    test_sort_search();
    test_ops();
    test_expr();
    test_functions();
    test_relations();
    test_export();
    test_greek();
    test_venn();
    test_import();
    printf("\n%d verificacoes, %d falha(s)\n", g_run, g_fail);
    return g_fail ? 1 : 0;
}
