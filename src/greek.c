/* greek.c */
#include "greek.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "utf8.h"

int greek_auto = 1;

static const GreekLetter TABLE[] = {
    { "alfa",    "alpha",   0x3B1 }, { "beta",    "beta",    0x3B2 },
    { "gama",    "gamma",   0x3B3 }, { "delta",   "delta",   0x3B4 },
    { "epsilon", "epsilon", 0x3B5 }, { "zeta",    "zeta",    0x3B6 },
    { "eta",     "eta",     0x3B7 }, { "teta",    "theta",   0x3B8 },
    { "iota",    "iota",    0x3B9 }, { "capa",    "kappa",   0x3BA },
    { "lambda",  "lamda",   0x3BB }, { "mi",      "mu",      0x3BC },
    { "ni",      "nu",      0x3BD }, { "csi",     "xi",      0x3BE },
    { "omicron", "omicron", 0x3BF }, { "pi",      "pi",      0x3C0 },
    { "ro",      "rho",     0x3C1 }, { "sigma",   "sigma",   0x3C3 },
    { "tau",     "tau",     0x3C4 }, { "upsilon", "upsilon", 0x3C5 },
    { "fi",      "phi",     0x3C6 }, { "qui",     "chi",     0x3C7 },
    { "psi",     "psi",     0x3C8 }, { "omega",   "omega",   0x3C9 },
};
#define TABLE_N (sizeof(TABLE) / sizeof(TABLE[0]))

static char g_notes[600];

const GreekLetter *greek_table(size_t *count)
{
    *count = TABLE_N;
    return TABLE;
}

static int encode(uint32_t cp, char *out)
{
    if (cp < 0x80) { out[0] = (char)cp; return 1; }
    if (cp < 0x800) {
        out[0] = (char)(0xC0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    out[0] = (char)(0xE0 | (cp >> 12));
    out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
    out[2] = (char)(0x80 | (cp & 0x3F));
    return 3;
}

/* procura nome (len bytes); aceita "alfa" (minuscula) ou "Alfa" (maiuscula) */
static int lookup(const char *name, size_t len, char *out)
{
    char low[16];
    if (len == 0 || len >= sizeof(low)) return 0;
    int upper = isupper((unsigned char)name[0]) != 0;
    for (size_t i = 0; i < len; i++) {
        if (!isalpha((unsigned char)name[i])) return 0;
        if (i > 0 && isupper((unsigned char)name[i])) return 0;   /* ALFA, aLfa: nao e nome */
        low[i] = (char)tolower((unsigned char)name[i]);
    }
    low[len] = '\0';
    for (size_t i = 0; i < TABLE_N; i++) {
        if (!strcmp(low, TABLE[i].pt) || !strcmp(low, TABLE[i].en)) {
            int n = encode(upper ? TABLE[i].lower - 0x20 : TABLE[i].lower, out);
            out[n] = '\0';
            return n;
        }
    }
    return 0;
}

static void add_note(const char *from, const char *to)
{
    char piece[96];
    snprintf(piece, sizeof(piece), "%s -> %s", from, to);
    if (strstr(g_notes, piece)) return;
    size_t cur = strlen(g_notes);
    if (cur + strlen(piece) + 3 >= sizeof(g_notes)) return;
    snprintf(g_notes + cur, sizeof(g_notes) - cur, "%s%s", cur ? ", " : "", piece);
}

void greek_clear_notes(void) { g_notes[0] = '\0'; }

void greek_print_notes(void)
{
    if (g_notes[0]) printf("  [GREGO] Convertido: %s\n", g_notes);
    g_notes[0] = '\0';
}

int greek_convert_token(const char *in, char *out, size_t outsz, char *err, size_t errsz)
{
    char g[8];
    size_t o = 0;

    if (!strchr(in, '\\')) {
        int n = greek_auto ? lookup(in, strlen(in), g) : 0;
        if (n && (size_t)n < outsz) { memcpy(out, g, (size_t)n + 1); add_note(in, g); }
        else snprintf(out, outsz, "%s", in);
        return 0;
    }
    for (const char *p = in; *p;) {
        if (*p != '\\') {
            if (o + 1 >= outsz) { snprintf(err, errsz, "elemento longo demais"); return -1; }
            out[o++] = *p++;
            continue;
        }
        const char *s = ++p;
        while (isalpha((unsigned char)*p)) p++;
        if (p == s) { snprintf(err, errsz, "barra invertida sem nome de letra grega (ex.: \\alfa, \\beta)"); return -1; }
        int n = lookup(s, (size_t)(p - s), g);
        if (!n) {
            snprintf(err, errsz, "nome de letra grega desconhecido: \\%.*s (veja a tabela no menu Letras gregas)",
                     (int)(p - s), s);
            return -1;
        }
        if (o + (size_t)n + 1 >= outsz) { snprintf(err, errsz, "elemento longo demais"); return -1; }
        memcpy(out + o, g, (size_t)n);
        o += (size_t)n;
    }
    out[o] = '\0';
    add_note(in, out);
    return 0;
}

void greek_convert_text(const char *in, char *out, size_t outsz)
{
    size_t o = 0;
    char g[8];
    const char *p = in;
    while (*p && o + 4 < outsz) {
        int slash = (*p == '\\');
        const char *s = slash ? p + 1 : p;
        const char *e = s;
        while (isalpha((unsigned char)*e)) e++;
        if (e > s) {
            int n = lookup(s, (size_t)(e - s), g);
            if (n) {
                memcpy(out + o, g, (size_t)n);
                o += (size_t)n;
                p = e;
                continue;
            }
            size_t len = (size_t)(e - p);
            if (o + len + 1 >= outsz) break;
            memcpy(out + o, p, len);
            o += len;
            p = e;
            continue;
        }
        out[o++] = *p++;
    }
    out[o] = '\0';
}
