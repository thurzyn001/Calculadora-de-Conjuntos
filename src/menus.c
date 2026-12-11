/* menus.c - interface de terminal */
#include "menus.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "export.h"
#include "greek.h"
#include "import.h"
#include "input.h"
#include "logger.h"
#include "platform.h"
#include "utf8.h"
#include "venn.h"

#define RULE "================================================================"
#define THIN "----------------------------------------------------------------"

/* ------------------------------------------------------------------ */
/* Sessao                                                              */
/* ------------------------------------------------------------------ */

void session_init(Session *s)
{
    set_init(&s->A);
    set_init(&s->B);
    set_init(&s->U);
    rel_init(&s->R);
    report_init(&s->rep);
    s->defined = 0;
    s->has_rel = 0;
}

void session_free(Session *s)
{
    set_free(&s->A);
    set_free(&s->B);
    set_free(&s->U);
    rel_free(&s->R);
    report_free(&s->rep);
}

/* ------------------------------------------------------------------ */
/* Utilidades de apresentacao                                          */
/* ------------------------------------------------------------------ */

static void banner(const char *title)
{
    platform_clear();
    printf("\n%s\n  %s\n%s\n", RULE, title, RULE);
}

static void print_indented(const char *text, const char *indent)
{
    const char *p = text;
    while (*p) {
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        printf("%s%.*s\n", indent, (int)len, p);
        if (!nl) break;
        p = nl + 1;
    }
}

/* mostra o resultado, grava no relatorio e no log */
static void emit(Session *s, const char *title, const StrBuf *body)
{
    char *txt = str_dup(body->s ? body->s : "");
    if (!txt) return;
    size_t n = strlen(txt);
    while (n > 0 && txt[n - 1] == '\n') txt[--n] = '\0';

    printf("\n  %s\n  %.*s\n", title, (int)utf8_count(title), THIN);
    print_indented(txt, "    ");
    report_add(&s->rep, title, txt);
    log_write(LOG_INFO, "operacao: %s", title);
    free(txt);
}

static void fmt_set_short(const Set *set, char *out, size_t n)
{
    StrBuf sb;
    sb_init(&sb);
    set_format(set, &sb);
    if (utf8_count(sb.s) > 56) {
        size_t cut = 0;
        for (int i = 0; i < 53 && sb.s[cut]; i++) {
            uint32_t cp;
            int k = utf8_decode(sb.s + cut, &cp);
            cut += k ? (size_t)k : 1;
        }
        snprintf(out, n, "%.*s...}", (int)cut, sb.s);
    } else {
        snprintf(out, n, "%s", sb.s);
    }
    sb_free(&sb);
}

static void show_state(const Session *s)
{
    char buf[400];
    printf("\n  Estado atual\n  %s\n", THIN);
    if (!s->defined) {
        printf("    Conjuntos ainda nao definidos.\n");
        return;
    }
    fmt_set_short(&s->A, buf, sizeof(buf));
    printf("    A = %s   [%zu]\n", buf, s->A.n);
    fmt_set_short(&s->B, buf, sizeof(buf));
    printf("    B = %s   [%zu]\n", buf, s->B.n);
    fmt_set_short(&s->U, buf, sizeof(buf));
    printf("    U = %s   [%zu]\n", buf, s->U.n);
    if (s->has_rel) printf("    R = %zu par(es) definido(s)\n", s->R.n);
    printf("    Registros no relatorio: %zu\n", s->rep.n);
}

static void build_context(const Session *s, StrBuf *sb)
{
    if (!s->defined) { sb_puts(sb, "Conjuntos nao definidos."); return; }
    sb_puts(sb, "A = "); set_format(&s->A, sb); sb_printf(sb, "  (%zu elementos)\n", s->A.n);
    sb_puts(sb, "B = "); set_format(&s->B, sb); sb_printf(sb, "  (%zu elementos)\n", s->B.n);
    sb_puts(sb, "U = "); set_format(&s->U, sb); sb_printf(sb, "  (%zu elementos)", s->U.n);
    if (s->has_rel) {
        sb_puts(sb, "\nR = ");
        rel_format(&s->R, sb);
    }
}

static int require_sets(const Session *s)
{
    if (!s->defined) {
        banner("AVISO");
        printf("  Defina os conjuntos A, B e U primeiro (opcao 1 do menu principal).\n");
        platform_pause();
        return 0;
    }
    return 1;
}

static int require_rel(const Session *s)
{
    if (!s->has_rel) {
        banner("AVISO");
        printf("  Nenhuma relacao ou funcao definida (opcoes 1 ou 2 deste menu).\n");
        platform_pause();
        return 0;
    }
    return 1;
}

static const char *yes_no(int v) { return v ? "Sim" : "Nao"; }

/* ------------------------------------------------------------------ */
/* 1. Definir conjuntos                                                */
/* ------------------------------------------------------------------ */

static void step_header(const char *title, const Set *A, const Set *B)
{
    char buf[400];
    banner(title);
    if (A) { fmt_set_short(A, buf, sizeof(buf)); printf("  A = %s   [%zu]\n", buf, A->n); }
    if (B) { fmt_set_short(B, buf, sizeof(buf)); printf("  B = %s   [%zu]\n", buf, B->n); }
    if (A || B) printf("\n");
}

static void greek_hint(void)
{
    printf("  Letras gregas: digite o nome (alfa, beta, gama, pi, omega...) ou \\alpha, \\beta.\n"
           "  A conversao e automatica; veja a tabela em \"Letras gregas\" no menu principal.\n\n");
}

static void commit_sets(Session *s, Set *A, Set *B, Set *U)
{
    set_free(&s->A); set_free(&s->B); set_free(&s->U);
    s->A = *A; s->B = *B; s->U = *U;
    s->defined = 1;
    if (s->has_rel) { rel_free(&s->R); s->has_rel = 0; }
    log_write(LOG_INFO, "conjuntos definidos: |A|=%zu |B|=%zu |U|=%zu", s->A.n, s->B.n, s->U.n);
}

static void show_defined(const Session *s)
{
    StrBuf v;
    banner("CONJUNTOS DEFINIDOS");
    show_state(s);
    sb_init(&v);
    venn_draw(&s->A, &s->B, &s->U, &v);
    printf("\n");
    print_indented(v.s, "  ");
    sb_free(&v);
    platform_pause();
}

/* le uma regiao do diagrama; ENTER = vazia; nao pode repetir elemento de prev[] */
static int ask_region(const char *prompt, Set *out, const Set *prev[], int nprev)
{
    char buf[INPUT_MAX], err[300];
    for (;;) {
        unsigned dups;
        InStatus st = input_line(prompt, buf, sizeof(buf));
        if (st == IN_EOF) return 0;
        if (st == IN_INVALID) continue;
        if (st == IN_EMPTY) { set_init(out); return 1; }
        greek_clear_notes();
        if (set_parse(buf, out, 1, &dups, err, sizeof(err)) != 0) {
            input_error("%s", err);
            continue;
        }
        greek_print_notes();
        const char *clash = NULL;
        for (int k = 0; k < nprev && !clash; k++)
            for (size_t i = 0; i < out->n && !clash; i++)
                if (set_has(prev[k], out->v[i])) clash = out->v[i];
        if (clash) {
            input_error("o elemento '%s' ja foi informado em outra regiao; cada elemento pertence a uma unica regiao.", clash);
            set_free(out);
            continue;
        }
        return 1;
    }
}

static void define_typed(Session *s)
{
    Set A, B, U, common;
    char buf[INPUT_MAX], err[300];

    set_init(&A); set_init(&B); set_init(&U);
    step_header("DEFINIR CONJUNTOS - DIGITAR (1 de 3: conjunto A)", NULL, NULL);
    printf("  Regras de entrada:\n"
           "    - separe os elementos por virgula, ponto e virgula ou espaco\n"
           "    - numeros usam ponto decimal (1.5); 1.0 e 1 sao o mesmo elemento\n"
           "    - chaves sao opcionais; use {} para o conjunto vazio\n"
           "    - elementos repetidos sao ignorados\n");
    greek_hint();
    if (!input_set("  Conjunto A: ", &A, 1)) goto abort;

    step_header("DEFINIR CONJUNTOS - DIGITAR (2 de 3: conjunto B)", &A, NULL);
    greek_hint();
    printf("  Elementos que aparecerem em A e B serao reconhecidos como comuns.\n\n");
    if (!input_set("  Conjunto B: ", &B, 1)) goto abort;

    for (;;) {
        unsigned dups;
        step_header("DEFINIR CONJUNTOS - DIGITAR (3 de 3: universo U)", &A, &B);
        set_intersection(&A, &B, &common);
        {
            StrBuf c;
            sb_init(&c);
            set_format(&common, &c);
            printf("  Elementos comuns detectados (A interseccao B): %s\n", c.s);
            sb_free(&c);
            set_free(&common);
        }
        printf("  O universo deve conter todos os elementos de A e B (e pode ter outros).\n"
               "  ENTER usa U = A uniao B.\n\n");
        InStatus st = input_line("  Universo U: ", buf, sizeof(buf));
        if (st == IN_EOF) goto abort;
        if (st == IN_INVALID) continue;
        if (st == IN_EMPTY) {
            if (set_union(&A, &B, &U) != 0) goto abort;
            break;
        }
        greek_clear_notes();
        if (set_parse(buf, &U, 1, &dups, err, sizeof(err)) != 0) {
            input_error("%s", err);
            platform_pause();
            continue;
        }
        greek_print_notes();
        Set missA, missB, all;
        set_difference(&A, &U, &missA);
        set_difference(&B, &U, &missB);
        if (missA.n || missB.n) {
            StrBuf m;
            sb_init(&m);
            set_union(&missA, &missB, &all);
            set_format(&all, &m);
            input_error("U deve conter todos os elementos de A e B. Faltam em U: %s", m.s);
            sb_free(&m);
            set_free(&all);
            set_free(&missA);
            set_free(&missB);
            set_free(&U);
            platform_pause();
            continue;
        }
        set_free(&missA);
        set_free(&missB);
        break;
    }
    commit_sets(s, &A, &B, &U);
    show_defined(s);
    return;
abort:
    set_free(&A); set_free(&B); set_free(&U);
}

static void define_regions(Session *s)
{
    Set onlyA, common, onlyB, outside, A, B, U, tmp;
    const Set *prev[3];

    set_init(&onlyA); set_init(&common); set_init(&onlyB); set_init(&outside);
    set_init(&A); set_init(&B); set_init(&U); set_init(&tmp);

    step_header("DEFINIR POR REGIOES DO DIAGRAMA DE VENN (1 de 4)", NULL, NULL);
    printf("  Informe os elementos de cada regiao. Cada elemento pertence a uma unica regiao.\n"
           "  ENTER deixa a regiao vazia.\n");
    greek_hint();
    printf("  Exemplo: somente A = 2, 3   comuns = 1, 4, pi   somente B = alfa, beta, gama\n\n");
    if (!ask_region("  Somente em A (nao esta em B): ", &onlyA, prev, 0)) goto abort;

    step_header("DEFINIR POR REGIOES DO DIAGRAMA DE VENN (2 de 4)", NULL, NULL);
    { char b[300]; fmt_set_short(&onlyA, b, sizeof(b)); printf("  Somente A = %s\n\n", b); }
    prev[0] = &onlyA;
    if (!ask_region("  Comuns a A e B: ", &common, prev, 1)) goto abort;

    step_header("DEFINIR POR REGIOES DO DIAGRAMA DE VENN (3 de 4)", NULL, NULL);
    { char b[300]; fmt_set_short(&onlyA, b, sizeof(b)); printf("  Somente A = %s\n", b);
      fmt_set_short(&common, b, sizeof(b)); printf("  Comuns    = %s\n\n", b); }
    prev[1] = &common;
    if (!ask_region("  Somente em B (nao esta em A): ", &onlyB, prev, 2)) goto abort;

    step_header("DEFINIR POR REGIOES DO DIAGRAMA DE VENN (4 de 4)", NULL, NULL);
    { char b[300]; fmt_set_short(&onlyA, b, sizeof(b)); printf("  Somente A = %s\n", b);
      fmt_set_short(&common, b, sizeof(b)); printf("  Comuns    = %s\n", b);
      fmt_set_short(&onlyB, b, sizeof(b)); printf("  Somente B = %s\n\n", b); }
    printf("  Elementos do universo que nao estao em A nem em B (ENTER = nenhum).\n\n");
    prev[2] = &onlyB;
    if (!ask_region("  Fora de A e B: ", &outside, prev, 3)) goto abort;

    set_union(&onlyA, &common, &A);
    set_union(&common, &onlyB, &B);
    set_union(&A, &B, &tmp);
    set_union(&tmp, &outside, &U);
    commit_sets(s, &A, &B, &U);
    set_free(&onlyA); set_free(&common); set_free(&onlyB); set_free(&outside); set_free(&tmp);
    show_defined(s);
    return;
abort:
    set_free(&onlyA); set_free(&common); set_free(&onlyB); set_free(&outside);
    set_free(&A); set_free(&B); set_free(&U); set_free(&tmp);
}

static void define_import(Session *s)
{
    char buf[INPUT_MAX], err[300];
    Set A, B, U;

    step_header("IMPORTAR CONJUNTOS DE ARQUIVO", NULL, NULL);
    printf("  Formatos aceitos (arquivo de texto UTF-8, .txt ou .csv):\n\n"
           "    1) Chave e valor, uma linha por conjunto:\n"
           "         A = {1, 2, 3, alfa}\n"
           "         B = 3, 4, beta\n"
           "         U = {1, 2, 3, 4, alfa, beta, 5}     (opcional)\n\n"
           "    2) Colunas CSV, com cabecalho (separador ; ou ,):\n"
           "         A;B;U\n"
           "         1;3;5\n"
           "         2;4;\n\n"
           "  Linhas iniciadas por # sao ignoradas. Sem U, usa-se A uniao B.\n\n");
    for (;;) {
        InStatus st = input_line("  Caminho do arquivo (ENTER cancela): ", buf, sizeof(buf));
        if (st == IN_EOF || st == IN_EMPTY) return;
        if (st == IN_INVALID) continue;
        size_t n = strlen(buf);
        if (n >= 2 && buf[0] == '"' && buf[n - 1] == '"') { buf[n - 1] = '\0'; memmove(buf, buf + 1, n - 1); }
        greek_clear_notes();
        if (import_sets(buf, &A, &B, &U, err, sizeof(err)) != 0) {
            input_error("%s", err);
            continue;
        }
        break;
    }
    log_write(LOG_INFO, "conjuntos importados de arquivo");
    commit_sets(s, &A, &B, &U);
    show_defined(s);
}

static void menu_define(Session *s)
{
    banner("DEFINIR CONJUNTOS");
    printf("   1  Digitar A e B  (os elementos comuns sao reconhecidos)\n"
           "   2  Montar pelas regioes do diagrama de Venn (somente A, comuns, somente B)\n"
           "   3  Importar de arquivo TXT/CSV\n"
           "   0  Voltar\n");
    int op = input_menu("\n  Opcao: ", 0, 3);
    if (op == 1) define_typed(s);
    else if (op == 2) define_regions(s);
    else if (op == 3) define_import(s);
}

/* ------------------------------------------------------------------ */
/* 2. Operacoes entre conjuntos                                        */
/* ------------------------------------------------------------------ */

static void emit_set(Session *s, const char *title, const char *label, const Set *r)
{
    StrBuf b;
    sb_init(&b);
    sb_printf(&b, "%s = ", label);
    set_format(r, &b);
    sb_printf(&b, "\nCardinalidade: %zu", r->n);
    emit(s, title, &b);
    sb_free(&b);
}

static void op_binary(Session *s, int kind)
{
    Set r;
    int rc = -1;
    const char *title = "", *label = "";
    switch (kind) {
        case 1: rc = set_union(&s->A, &s->B, &r);        title = "Uniao";                 label = "A uniao B"; break;
        case 2: rc = set_intersection(&s->A, &s->B, &r); title = "Interseccao";           label = "A interseccao B"; break;
        case 3: rc = set_difference(&s->A, &s->B, &r);   title = "Diferenca A - B";       label = "A - B"; break;
        case 4: rc = set_difference(&s->B, &s->A, &r);   title = "Diferenca B - A";       label = "B - A"; break;
        case 5: rc = set_symdiff(&s->A, &s->B, &r);      title = "Diferenca simetrica";   label = "A delta B"; break;
        case 6: rc = set_complement(&s->U, &s->A, &r);   title = "Complementar de A";     label = "A' (U - A)"; break;
        case 7: rc = set_complement(&s->U, &s->B, &r);   title = "Complementar de B";     label = "B' (U - B)"; break;
    }
    if (rc != 0) { input_error("memoria insuficiente."); return; }
    emit_set(s, title, label, &r);
    set_free(&r);
}

static void op_inclusion(Session *s)
{
    StrBuf b;
    int ab = set_is_subset(&s->A, &s->B), ba = set_is_subset(&s->B, &s->A);
    sb_init(&b);
    sb_printf(&b, "A contido em B (A subconjunto de B): %s\n", yes_no(ab));
    sb_printf(&b, "B contido em A (B subconjunto de A): %s\n", yes_no(ba));
    sb_printf(&b, "A igual a B: %s\n", yes_no(ab && ba));
    sb_printf(&b, "A subconjunto proprio de B: %s\n", yes_no(ab && !ba));
    sb_printf(&b, "B subconjunto proprio de A: %s\n", yes_no(ba && !ab));
    sb_printf(&b, "A e B disjuntos: %s", yes_no(set_disjoint(&s->A, &s->B)));
    emit(s, "Relacoes de inclusao e igualdade", &b);
    sb_free(&b);
}

static void op_cardinality(Session *s)
{
    Set u, i;
    StrBuf b;
    set_union(&s->A, &s->B, &u);
    set_intersection(&s->A, &s->B, &i);
    sb_init(&b);
    sb_printf(&b, "|A| = %zu\n|B| = %zu\n|U| = %zu\n", s->A.n, s->B.n, s->U.n);
    sb_printf(&b, "|A uniao B| = %zu\n|A interseccao B| = %zu\n", u.n, i.n);
    sb_printf(&b, "Verificacao: |A| + |B| - |A interseccao B| = %zu (igual a |A uniao B|: %s)",
              s->A.n + s->B.n - i.n, yes_no(s->A.n + s->B.n - i.n == u.n));
    emit(s, "Cardinalidades", &b);
    sb_free(&b);
    set_free(&u);
    set_free(&i);
}

static void op_cartesian(Session *s)
{
    Set a, b;
    StrBuf out;
    size_t total = s->A.n * s->B.n;
    set_clone(&s->A, &a); set_sort(&a, 0);
    set_clone(&s->B, &b); set_sort(&b, 0);
    sb_init(&out);
    sb_printf(&out, "|A x B| = %zu * %zu = %zu\n", s->A.n, s->B.n, total);
    if (total == 0) sb_puts(&out, "A x B = {}");
    else if (total > CARTESIAN_LIST)
        sb_printf(&out, "Produto grande demais para listar (limite %d pares).", CARTESIAN_LIST);
    else {
        sb_puts(&out, "A x B = {");
        for (size_t i = 0; i < a.n; i++)
            for (size_t j = 0; j < b.n; j++)
                sb_printf(&out, "%s(%s, %s)", (i || j) ? ", " : "", a.v[i], b.v[j]);
        sb_putc(&out, '}');
    }
    emit(s, "Produto cartesiano A x B", &out);
    sb_free(&out);
    set_free(&a);
    set_free(&b);
}

static void op_powerset(Session *s)
{
    Set a;
    StrBuf out;
    if (s->A.n > POWERSET_MAX) {
        printf("\n  [AVISO] Conjunto das partes limitado a |A| <= %d (|A| = %zu).\n",
               POWERSET_MAX, s->A.n);
        printf("          Numero de subconjuntos seria 2^%zu.\n", s->A.n);
        return;
    }
    set_clone(&s->A, &a);
    set_sort(&a, 0);
    sb_init(&out);
    size_t total = (size_t)1 << a.n;
    sb_printf(&out, "|P(A)| = 2^%zu = %zu\nP(A) =\n", a.n, total);
    for (size_t m = 0; m < total; m++) {
        sb_puts(&out, m ? "," : "{");
        if (m && m % 6 == 0) sb_putc(&out, '\n'); else if (m) sb_putc(&out, ' ');
        sb_putc(&out, '{');
        int first = 1;
        for (size_t i = 0; i < a.n; i++)
            if (m & ((size_t)1 << i)) {
                sb_printf(&out, "%s%s", first ? "" : ", ", a.v[i]);
                first = 0;
            }
        sb_putc(&out, '}');
    }
    sb_putc(&out, '}');
    emit(s, "Conjunto das partes P(A)", &out);
    sb_free(&out);
    set_free(&a);
}

static void op_venn(Session *s)
{
    StrBuf out;
    sb_init(&out);
    if (venn_draw(&s->A, &s->B, &s->U, &out) != 0) {
        sb_free(&out);
        input_error("memoria insuficiente.");
        return;
    }
    emit(s, "Diagrama de Venn (A, B, U)", &out);
    sb_free(&out);
}

static void menu_operations(Session *s)
{
    if (!require_sets(s)) return;
    for (;;) {
        banner("OPERACOES ENTRE CONJUNTOS");
        printf("   1  Uniao                     (A uniao B)\n"
               "   2  Interseccao               (A interseccao B)\n"
               "   3  Diferenca                 (A - B)\n"
               "   4  Diferenca                 (B - A)\n"
               "   5  Diferenca simetrica\n"
               "   6  Complementar de A         (U - A)\n"
               "   7  Complementar de B         (U - B)\n"
               "   8  Inclusao, igualdade e disjuncao\n"
               "   9  Cardinalidades\n"
               "  10  Produto cartesiano        (A x B)\n"
               "  11  Conjunto das partes       (P(A))\n"
               "  12  Diagrama de Venn          (A, B, U)\n"
               "  13  Executar todas as operacoes\n"
               "   0  Voltar\n");
        int op = input_menu("\n  Opcao: ", 0, 13);
        if (op <= 0) return;
        banner("RESULTADO");
        if (op <= 7) op_binary(s, op);
        else if (op == 8) op_inclusion(s);
        else if (op == 9) op_cardinality(s);
        else if (op == 10) op_cartesian(s);
        else if (op == 11) op_powerset(s);
        else if (op == 12) op_venn(s);
        else {
            for (int k = 1; k <= 7; k++) op_binary(s, k);
            op_inclusion(s);
            op_cardinality(s);
            op_cartesian(s);
            op_powerset(s);
            op_venn(s);
        }
        platform_pause();
    }
}

/* ------------------------------------------------------------------ */
/* 3. Relacoes e funcoes                                               */
/* ------------------------------------------------------------------ */

static void rel_report_out_of_range(const Session *s)
{
    int shown = 0;
    for (size_t i = 0; i < s->R.n; i++) {
        if (!set_has(&s->A, s->R.p[i].a) || !set_has(&s->B, s->R.p[i].b)) {
            if (shown++ < 3)
                printf("  [AVISO] O par (%s, %s) nao pertence a A x B.\n", s->R.p[i].a, s->R.p[i].b);
        }
    }
    if (shown > 3) printf("  [AVISO] ... e mais %d par(es) fora de A x B.\n", shown - 3);
}

static void do_show_relation(Session *s)
{
    StrBuf b;
    int inside = 1;
    for (size_t i = 0; i < s->R.n; i++)
        if (!set_has(&s->A, s->R.p[i].a) || !set_has(&s->B, s->R.p[i].b)) inside = 0;
    sb_init(&b);
    sb_puts(&b, "R = ");
    rel_format(&s->R, &b);
    sb_printf(&b, "\nNumero de pares: %zu\nR contida em A x B: %s", s->R.n, yes_no(inside));
    emit(s, "Relacao R", &b);
    sb_free(&b);
}

static void do_classify(Session *s)
{
    FuncInfo fi;
    StrBuf why, b;
    sb_init(&why);
    sb_init(&b);
    rel_classify(&s->R, &s->A, &s->B, &fi, &why);
    sb_printf(&b, "E funcao de A em B: %s\n", yes_no(fi.is_function));
    if (fi.is_function) {
        sb_printf(&b, "Injetora:   %s\nSobrejetora: %s\nBijetora:   %s\n",
                  yes_no(fi.injective), yes_no(fi.surjective), yes_no(fi.bijective));
    }
    sb_puts(&b, "Justificativa:\n");
    sb_puts(&b, why.s ? why.s : "");
    emit(s, "Classificacao da funcao", &b);
    sb_free(&why);
    sb_free(&b);
}

static void do_properties(Session *s)
{
    RelProps pr;
    StrBuf why, b;
    sb_init(&why);
    sb_init(&b);
    if (rel_properties(&s->R, &s->A, &pr, &why) != 0) {
        sb_puts(&b, why.s ? why.s : "");
        emit(s, "Propriedades da relacao (nao aplicavel)", &b);
    } else {
        sb_printf(&b, "Reflexiva:     %s\nIrreflexiva:   %s\nSimetrica:     %s\n"
                      "Antissimetrica: %s\nTransitiva:    %s\n",
                  yes_no(pr.reflexive), yes_no(pr.irreflexive), yes_no(pr.symmetric),
                  yes_no(pr.antisymmetric), yes_no(pr.transitive));
        sb_printf(&b, "Relacao de equivalencia: %s\nRelacao de ordem parcial: %s\n",
                  yes_no(pr.equivalence), yes_no(pr.partial_order));
        if (pr.equivalence) {
            sb_puts(&b, "Classes de equivalencia:\n");
            rel_classes(&s->R, &s->A, &b);
        }
        if (why.len) { sb_puts(&b, "Justificativa:\n"); sb_puts(&b, why.s); }
        emit(s, "Propriedades da relacao em A", &b);
    }
    sb_free(&why);
    sb_free(&b);
}

static void do_domain_image(Session *s)
{
    Set d, im;
    Relation inv;
    FuncInfo fi;
    StrBuf b, w;
    sb_init(&b);
    sb_init(&w);
    rel_domain(&s->R, &d);
    rel_image(&s->R, &im);
    rel_inverse(&s->R, &inv);
    rel_classify(&s->R, &s->A, &s->B, &fi, &w);
    sb_puts(&b, "Dominio Dom(R) = "); set_format(&d, &b);
    sb_puts(&b, "\nImagem Im(R) = "); set_format(&im, &b);
    sb_puts(&b, "\nRelacao inversa R^-1 = "); rel_format(&inv, &b);
    sb_printf(&b, "\nR^-1 e funcao de B em A: %s",
              yes_no(fi.bijective));
    emit(s, "Dominio, imagem e inversa", &b);
    sb_free(&b);
    sb_free(&w);
    set_free(&d);
    set_free(&im);
    rel_free(&inv);
}

static void menu_relations(Session *s)
{
    if (!require_sets(s)) return;
    for (;;) {
        banner("RELACOES E FUNCOES");
        printf("   1  Definir relacao/funcao por pares        ex.: (1,a) (2,b)\n"
               "   2  Definir funcao por expressao f(x)       ex.: 2*x + 1\n"
               "   3  Mostrar relacao atual\n"
               "   4  Classificar funcao (injetora, sobrejetora, bijetora)\n"
               "   5  Propriedades (reflexiva, simetrica, transitiva, ...)\n"
               "   6  Dominio, imagem e relacao inversa\n"
               "   0  Voltar\n");
        int op = input_menu("\n  Opcao: ", 0, 6);
        if (op <= 0) return;

        if (op == 1) {
            char buf[INPUT_MAX], err[300];
            Relation r;
            banner("DEFINIR RELACAO OU FUNCAO POR PARES");
            greek_hint();
            printf("  Informe os pares (a,b) com a em A e b em B. Ex.: (1,alfa) (2,beta) (3,alfa)\n\n");
            for (;;) {
                if (!input_nonempty("  R = ", buf, sizeof(buf))) return;
                greek_clear_notes();
                if (rel_parse(buf, &r, err, sizeof(err)) == 0) break;
                input_error("%s", err);
            }
            greek_print_notes();
            rel_free(&s->R);
            s->R = r;
            s->has_rel = 1;
            rel_report_out_of_range(s);
            log_write(LOG_INFO, "relacao definida com %zu pares", r.n);
            do_show_relation(s);
            platform_pause();
        } else if (op == 2) {
            char buf[INPUT_MAX], err[300];
            Relation r;
            StrBuf notes;
            banner("DEFINIR FUNCAO POR EXPRESSAO");
            printf("  Operadores: + - * / ^ ( )   Funcoes: sqrt abs sin cos tan ln log exp floor ceil\n"
                   "  Constantes: pi, e   Variavel: x   (A deve ser numerico; use 2*x, nao 2x)\n\n");
            int ok = 0;
            for (;;) {
                if (!input_nonempty("  f(x) = ", buf, sizeof(buf))) return;
                sb_init(&notes);
                if (rel_from_expr(buf, &s->A, &r, &notes, err, sizeof(err)) == 0) { ok = 1; break; }
                input_error("%s", err);
                sb_free(&notes);
                if (strncmp(err, "expressao invalida", 18) != 0) break;  /* so repete em erro de sintaxe */
            }
            if (!ok) { platform_pause(); continue; }
            rel_free(&s->R);
            s->R = r;
            s->has_rel = 1;
            if (notes.len) printf("%s", notes.s);
            log_write(LOG_INFO, "funcao definida por expressao: %s", buf);
            sb_free(&notes);
            do_show_relation(s);
            do_classify(s);
            platform_pause();
        } else if (op == 3) {
            if (require_rel(s)) { banner("RELACAO ATUAL"); do_show_relation(s); platform_pause(); }
        } else if (op == 4) {
            if (require_rel(s)) { banner("CLASSIFICACAO DA FUNCAO"); do_classify(s); platform_pause(); }
        } else if (op == 5) {
            if (require_rel(s)) { banner("PROPRIEDADES DA RELACAO"); do_properties(s); platform_pause(); }
        } else if (op == 6) {
            if (require_rel(s)) { banner("DOMINIO, IMAGEM E INVERSA"); do_domain_image(s); platform_pause(); }
        }
    }
}

/* ------------------------------------------------------------------ */
/* 4. Ordenacao e busca                                                */
/* ------------------------------------------------------------------ */

static Set *pick_set(Session *s, const char *what)
{
    printf("\n  Escolha o conjunto %s:\n    1  A\n    2  B\n    3  U\n", what);
    int c = input_menu("  Conjunto: ", 1, 3);
    if (c < 0) return NULL;
    return c == 1 ? &s->A : c == 2 ? &s->B : &s->U;
}

static void do_sort(Session *s, int desc)
{
    banner(desc ? "ORDENAR EM ORDEM DECRESCENTE" : "ORDENAR EM ORDEM CRESCENTE");
    Set *t = pick_set(s, "a ordenar");
    if (!t) return;
    StrBuf b;
    sb_init(&b);
    const char *name = t == &s->A ? "A" : t == &s->B ? "B" : "U";
    set_sort(t, desc);
    sb_printf(&b, "%s ordenado em ordem %s (merge sort recursivo):\n%s = ",
              name, desc ? "decrescente" : "crescente", name);
    set_format(t, &b);
    emit(s, "Ordenacao", &b);
    sb_free(&b);
    platform_pause();
}

static void do_search(Session *s)
{
    char buf[INPUT_MAX], norm[ELEM_MAX_BYTES + 8], err[200];
    banner("BUSCA DE ELEMENTO");
    Set *t = pick_set(s, "onde buscar");
    if (!t) return;
    const char *name = t == &s->A ? "A" : t == &s->B ? "B" : "U";
    greek_hint();
    for (;;) {
        if (!input_nonempty("  Elemento a buscar: ", buf, sizeof(buf))) return;
        greek_clear_notes();
        if (elem_normalize(buf, norm, sizeof(norm), err, sizeof(err)) == 0) break;
        input_error("%s", err);
    }
    greek_print_notes();
    unsigned lsteps, bsteps;
    long li = set_lsearch(t, norm, &lsteps);
    int was_sorted = set_is_sorted(t);
    set_sort(t, 0);
    long bi = set_bsearch(t, norm, &bsteps);

    StrBuf b;
    sb_init(&b);
    sb_printf(&b, "Elemento: %s   Conjunto: %s\n", norm, name);
    if (li >= 0) sb_printf(&b, "Busca linear:  encontrado na posicao %ld (%u comparacoes)\n", li + 1, lsteps);
    else sb_printf(&b, "Busca linear:  nao encontrado (%u comparacoes)\n", lsteps);
    if (bi >= 0) sb_printf(&b, "Busca binaria: encontrado na posicao %ld (%u comparacoes)", bi + 1, bsteps);
    else sb_printf(&b, "Busca binaria: nao encontrado (%u comparacoes)", bsteps);
    if (!was_sorted)
        sb_printf(&b, "\nNota: %s foi ordenado em ordem crescente para a busca binaria; "
                      "posicao da busca linear refere-se a ordem anterior.", name);
    emit(s, "Busca de elemento", &b);
    sb_free(&b);
    platform_pause();
}

static void menu_sort_search(Session *s)
{
    if (!require_sets(s)) return;
    for (;;) {
        banner("ORDENACAO E BUSCA");
        printf("   1  Ordenar em ordem crescente   (merge sort recursivo)\n"
               "   2  Ordenar em ordem decrescente (merge sort recursivo)\n"
               "   3  Buscar elemento              (linear e binaria)\n"
               "   0  Voltar\n");
        int op = input_menu("\n  Opcao: ", 0, 3);
        if (op <= 0) return;
        if (op == 1) do_sort(s, 0);
        else if (op == 2) do_sort(s, 1);
        else do_search(s);
    }
}

/* ------------------------------------------------------------------ */
/* 5. Exportacao                                                       */
/* ------------------------------------------------------------------ */

static void do_export(Session *s, ExportFormat f, StrBuf *ctx)
{
    char path[260];
    export_make_path(f, path, sizeof(path));
    if (export_write(f, &s->rep, ctx->s, path) == 0) {
        printf("  [OK] %-24s -> %s\n", export_name(f), path);
        log_write(LOG_INFO, "exportado: %s", path);
    } else {
        printf("  [ERRO] Falha ao gravar %s (%s).\n", export_name(f), path);
        log_write(LOG_ERROR, "falha ao exportar: %s", path);
    }
}

static void menu_export(Session *s)
{
    for (;;) {
        banner("EXPORTAR RELATORIO");
        printf("  Registros acumulados: %zu   Pasta de saida: %s/\n\n", s->rep.n, EXPORT_DIR);
        printf("   1  TXT\n"
               "   2  CSV   (Excel, separador ponto e virgula, UTF-8)\n"
               "   3  XLSX  (Excel nativo, planilhas Relatorio e Contexto)\n"
               "   4  HTML  (abre no navegador e Excel)\n"
               "   5  JSON\n"
               "   6  PDF\n"
               "   7  Todos os formatos\n"
               "   8  Limpar relatorio\n"
               "   0  Voltar\n");
        int op = input_menu("\n  Opcao: ", 0, 8);
        if (op <= 0) return;
        banner("EXPORTAR RELATORIO");
        if (op == 8) {
            report_clear(&s->rep);
            log_write(LOG_INFO, "relatorio limpo");
            printf("  Relatorio limpo.\n");
            platform_pause();
            continue;
        }
        if (s->rep.n == 0) {
            printf("  [AVISO] O relatorio esta vazio. Execute operacoes antes de exportar.\n");
            platform_pause();
            continue;
        }
        StrBuf ctx;
        sb_init(&ctx);
        build_context(s, &ctx);
        platform_mkdir(EXPORT_DIR);
        if (op == 7) {
            for (int f = 0; f < FMT_COUNT; f++) do_export(s, (ExportFormat)f, &ctx);
        } else {
            do_export(s, (ExportFormat)(op - 1), &ctx);
        }
        sb_free(&ctx);
        platform_pause();
    }
}

/* ------------------------------------------------------------------ */
/* 6. Letras gregas                                                    */
/* ------------------------------------------------------------------ */

static void menu_greek(void)
{
    for (;;) {
        size_t n = 0;
        const GreekLetter *t = greek_table(&n);
        banner("LETRAS GREGAS - TABELA E CONVERSOR");
        printf("  Conversao automatica nas entradas: %s\n"
               "  Digite o nome (alfa, pi) ou com barra (\\alpha, \\Alfa) ao inserir conjuntos/pares.\n\n",
               greek_auto ? "ATIVADA" : "DESATIVADA (somente \\nome)");

        size_t half = (n + 1) / 2;
        for (size_t i = 0; i < half; i++) {
            char lo1[8], up1[8], cap1[16];
            snprintf(cap1, sizeof(cap1), "%s", t[i].pt);
            cap1[0] = (char)((unsigned char)cap1[0] - 'a' + 'A');
            greek_convert_text(t[i].pt, lo1, sizeof(lo1));
            greek_convert_text(cap1, up1, sizeof(up1));
            printf("  %-8s / %-8s  %s  %s", t[i].pt, t[i].en, lo1, up1);
            if (i + half < n) {
                const GreekLetter *r = &t[i + half];
                char lo2[8], up2[8], cap2[16];
                snprintf(cap2, sizeof(cap2), "%s", r->pt);
                cap2[0] = (char)((unsigned char)cap2[0] - 'a' + 'A');
                greek_convert_text(r->pt, lo2, sizeof(lo2));
                greek_convert_text(cap2, up2, sizeof(up2));
                printf("      |  %-8s / %-8s  %s  %s", r->pt, r->en, lo2, up2);
            }
            printf("\n");
        }
        printf("\n   1  Converter texto para letras gregas (para copiar ou testar)\n"
               "   2  %s conversao automatica sem barra\n"
               "   0  Voltar\n",
               greek_auto ? "Desativar" : "Ativar");
        int op = input_menu("\n  Opcao: ", 0, 2);
        if (op <= 0) return;
        if (op == 1) {
            char in[INPUT_MAX], out[INPUT_MAX];
            banner("CONVERSOR DE LETRAS GREGAS");
            printf("  Exemplo: {1, 2, 3, 4, pi} e {alfa, beta, gama, 1, 4, pi}\n"
                   "  ENTER cancela.\n\n");
            InStatus st = input_line("  Texto: ", in, sizeof(in));
            if (st == IN_EOF) return;
            if (st == IN_OK) {
                greek_convert_text(in, out, sizeof(out));
                printf("\n  Resultado:\n    %s\n", out);
                platform_pause();
            }
        } else {
            greek_auto = !greek_auto;
            log_write(LOG_INFO, "conversao automatica de letras gregas: %s",
                      greek_auto ? "ativada" : "desativada");
        }
    }
}

/* ------------------------------------------------------------------ */
/* Ajuda, log e menu principal                                         */
/* ------------------------------------------------------------------ */

static void show_help(void)
{
    banner("AJUDA");
    printf("  Fluxo de uso:\n"
           "    1. Defina A, B e o universo U (opcao 1): digitando, por regioes de Venn, ou importando.\n"
           "    2. Execute operacoes, diagrama de Venn, relacoes ou funcoes (opcoes 2 e 3).\n"
           "    3. Cada resultado e registrado automaticamente no relatorio.\n"
           "    4. Exporte o relatorio em TXT, CSV, XLSX, HTML, JSON ou PDF (opcao 5).\n\n"
           "  Letras gregas sem copiar simbolos:\n"
           "    Digite 'alfa, beta, gama, pi' ou '\\alpha, \\beta' diretamente nas entradas.\n"
           "    Consulte a tabela completa e o conversor na opcao 6 do menu principal.\n\n"
           "  Formato de entrada:\n"
           "    Conjuntos:  {1, 2, 3}   ou   1 2 3   ou   {alfa, beta, pi}   ou   {}\n"
           "    Pares:      (1,a) (2,b)  ou  {(1,alfa), (2,beta)}\n"
           "    Funcoes:    2*x + 1,   x^2,   sqrt(x),   sin(pi*x)\n\n"
           "  Arquivos gerados:\n"
           "    %s   registro de eventos\n"
           "    %s/   relatorios exportados\n", LOG_PATH, EXPORT_DIR);
}

void menu_main(Session *s)
{
    for (;;) {
        banner(APP_NAME " v" APP_VERSION);
        show_state(s);
        printf("\n   1  Definir conjuntos A, B e universo U\n"
               "   2  Operacoes entre conjuntos e diagrama de Venn\n"
               "   3  Relacoes e funcoes\n"
               "   4  Ordenacao e busca\n"
               "   5  Exportar relatorio\n"
               "   6  Letras gregas (tabela e conversor)\n"
               "   7  Ver registro (log)\n"
               "   8  Ajuda\n"
               "   0  Sair\n");
        int op = input_menu("\n  Opcao: ", 0, 8);
        if (op <= 0) return;
        switch (op) {
            case 1: menu_define(s); break;
            case 2: menu_operations(s); break;
            case 3: menu_relations(s); break;
            case 4: menu_sort_search(s); break;
            case 5: menu_export(s); break;
            case 6: menu_greek(); break;
            case 7:
                banner("REGISTRO (ULTIMAS 25 LINHAS)");
                log_print_tail(25);
                platform_pause();
                break;
            case 8:
                show_help();
                platform_pause();
                break;
        }
    }
}
