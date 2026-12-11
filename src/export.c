/* export.c */
#include "export.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "common.h"
#include "utf8.h"

static const char *EXT[FMT_COUNT]  = { "txt", "csv", "xlsx", "html", "json", "pdf" };
static const char *NAME[FMT_COUNT] = { "TXT", "CSV (Excel)", "XLSX (Excel)", "HTML (navegador)", "JSON", "PDF" };

const char *export_extension(ExportFormat f) { return EXT[f]; }
const char *export_name(ExportFormat f)      { return NAME[f]; }

void export_make_path(ExportFormat f, char *out, size_t n)
{
    char stamp[32];
    time_t t = time(NULL);
    strftime(stamp, sizeof(stamp), "%Y%m%d_%H%M%S", localtime(&t));
    snprintf(out, n, "%s/relatorio_%s.%s", EXPORT_DIR, stamp, EXT[f]);
}

static void now_str(char *out, size_t n)
{
    time_t t = time(NULL);
    strftime(out, n, "%Y-%m-%d %H:%M:%S", localtime(&t));
}

/* ------------------------------------------------------------------ */
/* TXT                                                                 */
/* ------------------------------------------------------------------ */

static void put_indented(FILE *f, const char *text, const char *indent)
{
    const char *p = text;
    while (*p) {
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        fputs(indent, f);
        fwrite(p, 1, len, f);
        fputc('\n', f);
        if (!nl) break;
        p = nl + 1;
    }
}

static int write_txt(const Report *r, const char *ctx, const char *path)
{
    FILE *f = fopen(path, "wb");
    char now[32];
    if (!f) return -1;
    now_str(now, sizeof(now));
    fputs("================================================================\n", f);
    fprintf(f, " %s - RELATORIO\n", APP_NAME);
    fprintf(f, " Gerado em: %s\n", now);
    fputs("================================================================\n\n", f);
    fputs("CONTEXTO\n", f);
    put_indented(f, ctx, "  ");
    fputs("\n----------------------------------------------------------------\n\n", f);
    for (size_t i = 0; i < r->n; i++) {
        fprintf(f, "[%zu] %s  (%s)\n", i + 1, r->e[i].title, r->e[i].stamp);
        put_indented(f, r->e[i].body, "    ");
        fputc('\n', f);
    }
    fprintf(f, "Total de registros: %zu\n", r->n);
    return fclose(f) == 0 ? 0 : -1;
}

/* ------------------------------------------------------------------ */
/* CSV (ponto e virgula + BOM UTF-8: abre corretamente no Excel pt-BR) */
/* ------------------------------------------------------------------ */

static void csv_cell(FILE *f, const char *s)
{
    fputc('"', f);
    if (*s == '=' || *s == '+' || *s == '-' || *s == '@') fputc('\'', f);  /* evita injecao de formula */
    for (; *s; s++) {
        if (*s == '"') fputs("\"\"", f);
        else if (*s == '\n') fputs(" | ", f);
        else if (*s == '\r') { }
        else fputc(*s, f);
    }
    fputc('"', f);
}

static int write_csv(const Report *r, const char *ctx, const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    fputs("\xEF\xBB\xBF", f);
    fputs("\"Numero\";\"Data/Hora\";\"Operacao\";\"Resultado\"\r\n", f);
    fputs("\"0\";\"\";\"Contexto\";", f);
    csv_cell(f, ctx);
    fputs("\r\n", f);
    for (size_t i = 0; i < r->n; i++) {
        fprintf(f, "\"%zu\";", i + 1);
        csv_cell(f, r->e[i].stamp);
        fputc(';', f);
        csv_cell(f, r->e[i].title);
        fputc(';', f);
        csv_cell(f, r->e[i].body);
        fputs("\r\n", f);
    }
    return fclose(f) == 0 ? 0 : -1;
}

/* ------------------------------------------------------------------ */
/* HTML                                                                */
/* ------------------------------------------------------------------ */

static void html_text(FILE *f, const char *s)
{
    for (; *s; s++) {
        switch (*s) {
            case '&':  fputs("&amp;", f); break;
            case '<':  fputs("&lt;", f); break;
            case '>':  fputs("&gt;", f); break;
            case '"':  fputs("&quot;", f); break;
            case '\n': fputs("<br>", f); break;
            case '\r': break;
            default:   fputc(*s, f);
        }
    }
}

static int write_html(const Report *r, const char *ctx, const char *path)
{
    FILE *f = fopen(path, "wb");
    char now[32];
    if (!f) return -1;
    now_str(now, sizeof(now));
    fputs("<!DOCTYPE html>\n<html lang=\"pt-BR\">\n<head>\n<meta charset=\"utf-8\">\n", f);
    fprintf(f, "<title>%s - Relatorio</title>\n", APP_NAME);
    fputs("<style>\n"
          "body{font-family:Segoe UI,Arial,sans-serif;margin:2em;color:#222}\n"
          "h1{border-bottom:3px solid #1f4e79;padding-bottom:.3em;color:#1f4e79}\n"
          "table{border-collapse:collapse;width:100%}\n"
          "th{background:#1f4e79;color:#fff;text-align:left}\n"
          "th,td{border:1px solid #999;padding:6px 10px;vertical-align:top}\n"
          "tr:nth-child(even){background:#eef3f8}\n"
          "td.n{width:3em;text-align:right}td.t{width:20%;font-weight:bold}\n"
          "td.r{font-family:Consolas,monospace;white-space:pre-wrap}\n"
          ".ctx{background:#f5f5f5;border-left:4px solid #1f4e79;padding:.6em 1em;font-family:Consolas,monospace}\n"
          "</style>\n</head>\n<body>\n", f);
    fprintf(f, "<h1>%s</h1>\n<p>Gerado em: %s</p>\n", APP_NAME, now);
    fputs("<h2>Contexto</h2>\n<div class=\"ctx\">", f);
    html_text(f, ctx);
    fputs("</div>\n<h2>Resultados</h2>\n<table>\n"
          "<tr><th>N</th><th>Data/Hora</th><th>Operacao</th><th>Resultado</th></tr>\n", f);
    for (size_t i = 0; i < r->n; i++) {
        fprintf(f, "<tr><td class=\"n\">%zu</td><td>", i + 1);
        html_text(f, r->e[i].stamp);
        fputs("</td><td class=\"t\">", f);
        html_text(f, r->e[i].title);
        fputs("</td><td class=\"r\">", f);
        html_text(f, r->e[i].body);
        fputs("</td></tr>\n", f);
    }
    fprintf(f, "</table>\n<p>Total de registros: %zu</p>\n</body>\n</html>\n", r->n);
    return fclose(f) == 0 ? 0 : -1;
}

/* ------------------------------------------------------------------ */
/* XLSX (Office Open XML em ZIP sem compressao, gerado manualmente)    */
/* ------------------------------------------------------------------ */

typedef struct {
    char     name[64];
    uint32_t crc, size, off;
} ZipEntry;

typedef struct {
    FILE    *f;
    ZipEntry e[16];
    int      n;
} Zip;

static uint32_t crc32_buf(const char *data, size_t len)
{
    static uint32_t table[256];
    static int ready = 0;
    if (!ready) {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
        ready = 1;
    }
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) crc = table[(crc ^ (unsigned char)data[i]) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

static void w16(FILE *f, unsigned v) { fputc(v & 0xFF, f); fputc((v >> 8) & 0xFF, f); }
static void w32(FILE *f, uint32_t v) { w16(f, v & 0xFFFF); w16(f, v >> 16); }

#define ZIP_DATE 22561u    /* 2024-01-01 */

static void zip_add(Zip *z, const char *name, const char *data, size_t len)
{
    if (z->n >= 16) return;
    ZipEntry *e = &z->e[z->n++];
    snprintf(e->name, sizeof(e->name), "%s", name);
    e->crc = crc32_buf(data, len);
    e->size = (uint32_t)len;
    e->off = (uint32_t)ftell(z->f);
    w32(z->f, 0x04034b50u);
    w16(z->f, 20);
    w16(z->f, 0x0800);          /* nomes em UTF-8 */
    w16(z->f, 0);               /* sem compressao */
    w16(z->f, 0);
    w16(z->f, ZIP_DATE);
    w32(z->f, e->crc);
    w32(z->f, e->size);
    w32(z->f, e->size);
    w16(z->f, (unsigned)strlen(name));
    w16(z->f, 0);
    fputs(name, z->f);
    if (len) fwrite(data, 1, len, z->f);
}

static void zip_finish(Zip *z)
{
    uint32_t start = (uint32_t)ftell(z->f);
    for (int i = 0; i < z->n; i++) {
        ZipEntry *e = &z->e[i];
        w32(z->f, 0x02014b50u);
        w16(z->f, 20); w16(z->f, 20);
        w16(z->f, 0x0800); w16(z->f, 0);
        w16(z->f, 0); w16(z->f, ZIP_DATE);
        w32(z->f, e->crc); w32(z->f, e->size); w32(z->f, e->size);
        w16(z->f, (unsigned)strlen(e->name));
        w16(z->f, 0); w16(z->f, 0); w16(z->f, 0); w16(z->f, 0);
        w32(z->f, 0);
        w32(z->f, e->off);
        fputs(e->name, z->f);
    }
    uint32_t end = (uint32_t)ftell(z->f);
    w32(z->f, 0x06054b50u);
    w16(z->f, 0); w16(z->f, 0);
    w16(z->f, (unsigned)z->n); w16(z->f, (unsigned)z->n);
    w32(z->f, end - start);
    w32(z->f, start);
    w16(z->f, 0);
}

static void xml_text(StrBuf *sb, const char *s)
{
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        switch (c) {
            case '&':  sb_puts(sb, "&amp;"); break;
            case '<':  sb_puts(sb, "&lt;"); break;
            case '>':  sb_puts(sb, "&gt;"); break;
            case '"':  sb_puts(sb, "&quot;"); break;
            case '\n': sb_puts(sb, "&#10;"); break;
            case '\t': sb_puts(sb, "&#9;"); break;
            default:   if (c >= 0x20) sb_putc(sb, (char)c);
        }
    }
}

static void xl_str(StrBuf *sb, char col, int row, int style, const char *text)
{
    sb_printf(sb, "<c r=\"%c%d\" s=\"%d\" t=\"inlineStr\"><is><t xml:space=\"preserve\">", col, row, style);
    xml_text(sb, text);
    sb_puts(sb, "</t></is></c>");
}

#define XML_HEAD "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
#define NS_MAIN  "http://schemas.openxmlformats.org/spreadsheetml/2006/main"
#define NS_REL   "http://schemas.openxmlformats.org/officeDocument/2006/relationships"
#define NS_PKG   "http://schemas.openxmlformats.org/package/2006/relationships"

#define ZSTR(z, name, lit) zip_add((z), (name), (lit), strlen(lit))

static int write_xlsx(const Report *r, const char *ctx, const char *path)
{
    Zip z;
    StrBuf s1, s2;
    z.n = 0;
    z.f = fopen(path, "wb");
    if (!z.f) return -1;

    ZSTR(&z, "[Content_Types].xml",
        XML_HEAD "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
        "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
        "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
        "<Override PartName=\"/xl/workbook.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml\"/>"
        "<Override PartName=\"/xl/worksheets/sheet1.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml\"/>"
        "<Override PartName=\"/xl/worksheets/sheet2.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml\"/>"
        "<Override PartName=\"/xl/styles.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml\"/>"
        "</Types>");
    ZSTR(&z, "_rels/.rels",
        XML_HEAD "<Relationships xmlns=\"" NS_PKG "\">"
        "<Relationship Id=\"rId1\" Type=\"" NS_REL "/officeDocument\" Target=\"xl/workbook.xml\"/>"
        "</Relationships>");
    ZSTR(&z, "xl/workbook.xml",
        XML_HEAD "<workbook xmlns=\"" NS_MAIN "\" xmlns:r=\"" NS_REL "\"><sheets>"
        "<sheet name=\"Relatorio\" sheetId=\"1\" r:id=\"rId1\"/>"
        "<sheet name=\"Contexto\" sheetId=\"2\" r:id=\"rId2\"/>"
        "</sheets></workbook>");
    ZSTR(&z, "xl/_rels/workbook.xml.rels",
        XML_HEAD "<Relationships xmlns=\"" NS_PKG "\">"
        "<Relationship Id=\"rId1\" Type=\"" NS_REL "/worksheet\" Target=\"worksheets/sheet1.xml\"/>"
        "<Relationship Id=\"rId2\" Type=\"" NS_REL "/worksheet\" Target=\"worksheets/sheet2.xml\"/>"
        "<Relationship Id=\"rId3\" Type=\"" NS_REL "/styles\" Target=\"styles.xml\"/>"
        "</Relationships>");
    ZSTR(&z, "xl/styles.xml",
        XML_HEAD "<styleSheet xmlns=\"" NS_MAIN "\">"
        "<fonts count=\"3\">"
        "<font><sz val=\"11\"/><name val=\"Calibri\"/></font>"
        "<font><b/><sz val=\"11\"/><color rgb=\"FFFFFFFF\"/><name val=\"Calibri\"/></font>"
        "<font><sz val=\"10\"/><name val=\"Consolas\"/></font></fonts>"
        "<fills count=\"3\"><fill><patternFill patternType=\"none\"/></fill>"
        "<fill><patternFill patternType=\"gray125\"/></fill>"
        "<fill><patternFill patternType=\"solid\"><fgColor rgb=\"FF1F4E79\"/><bgColor indexed=\"64\"/></patternFill></fill></fills>"
        "<borders count=\"1\"><border><left/><right/><top/><bottom/><diagonal/></border></borders>"
        "<cellStyleXfs count=\"1\"><xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\"/></cellStyleXfs>"
        "<cellXfs count=\"4\">"
        "<xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\" xfId=\"0\"/>"
        "<xf numFmtId=\"0\" fontId=\"1\" fillId=\"2\" borderId=\"0\" xfId=\"0\" applyFont=\"1\" applyFill=\"1\"/>"
        "<xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\" xfId=\"0\" applyAlignment=\"1\"><alignment vertical=\"top\" wrapText=\"1\"/></xf>"
        "<xf numFmtId=\"0\" fontId=\"2\" fillId=\"0\" borderId=\"0\" xfId=\"0\" applyFont=\"1\" applyAlignment=\"1\"><alignment vertical=\"top\" wrapText=\"1\"/></xf>"
        "</cellXfs>"
        "<cellStyles count=\"1\"><cellStyle name=\"Normal\" xfId=\"0\" builtinId=\"0\"/></cellStyles>"
        "</styleSheet>");

    /* planilha 1: registros */
    sb_init(&s1);
    sb_puts(&s1, XML_HEAD "<worksheet xmlns=\"" NS_MAIN "\">"
        "<sheetViews><sheetView workbookViewId=\"0\"><pane ySplit=\"1\" topLeftCell=\"A2\" activePane=\"bottomLeft\" state=\"frozen\"/></sheetView></sheetViews>"
        "<cols><col min=\"1\" max=\"1\" width=\"8\" customWidth=\"1\"/><col min=\"2\" max=\"2\" width=\"20\" customWidth=\"1\"/>"
        "<col min=\"3\" max=\"3\" width=\"34\" customWidth=\"1\"/><col min=\"4\" max=\"4\" width=\"100\" customWidth=\"1\"/></cols><sheetData>");
    sb_puts(&s1, "<row r=\"1\">");
    xl_str(&s1, 'A', 1, 1, "Numero");
    xl_str(&s1, 'B', 1, 1, "Data/Hora");
    xl_str(&s1, 'C', 1, 1, "Operacao");
    xl_str(&s1, 'D', 1, 1, "Resultado");
    sb_puts(&s1, "</row>");
    for (size_t i = 0; i < r->n; i++) {
        int row = (int)i + 2;
        sb_printf(&s1, "<row r=\"%d\"><c r=\"A%d\" s=\"2\"><v>%zu</v></c>", row, row, i + 1);
        xl_str(&s1, 'B', row, 2, r->e[i].stamp);
        xl_str(&s1, 'C', row, 2, r->e[i].title);
        xl_str(&s1, 'D', row, 3, r->e[i].body);
        sb_puts(&s1, "</row>");
    }
    sb_puts(&s1, "</sheetData></worksheet>");
    zip_add(&z, "xl/worksheets/sheet1.xml", s1.s, s1.len);
    sb_free(&s1);

    /* planilha 2: contexto (uma linha por linha de texto) */
    sb_init(&s2);
    sb_puts(&s2, XML_HEAD "<worksheet xmlns=\"" NS_MAIN "\">"
        "<cols><col min=\"1\" max=\"1\" width=\"90\" customWidth=\"1\"/></cols><sheetData>"
        "<row r=\"1\">");
    xl_str(&s2, 'A', 1, 1, "Contexto");
    sb_puts(&s2, "</row>");
    {
        int row = 2;
        const char *p = ctx;
        while (*p) {
            const char *nl = strchr(p, '\n');
            size_t len = nl ? (size_t)(nl - p) : strlen(p);
            char *line = (char *)malloc(len + 1);
            if (!line) break;
            memcpy(line, p, len);
            line[len] = '\0';
            sb_printf(&s2, "<row r=\"%d\">", row);
            xl_str(&s2, 'A', row, 3, line);
            sb_puts(&s2, "</row>");
            free(line);
            row++;
            if (!nl) break;
            p = nl + 1;
        }
    }
    sb_puts(&s2, "</sheetData></worksheet>");
    zip_add(&z, "xl/worksheets/sheet2.xml", s2.s, s2.len);
    sb_free(&s2);

    zip_finish(&z);
    return fclose(z.f) == 0 ? 0 : -1;
}

/* ------------------------------------------------------------------ */
/* JSON                                                                */
/* ------------------------------------------------------------------ */


static void json_str(FILE *f, const char *s)
{
    fputc('"', f);
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        switch (c) {
            case '"':  fputs("\\\"", f); break;
            case '\\': fputs("\\\\", f); break;
            case '\n': fputs("\\n", f); break;
            case '\r': fputs("\\r", f); break;
            case '\t': fputs("\\t", f); break;
            default:
                if (c < 0x20) fprintf(f, "\\u%04x", c);
                else fputc(c, f);
        }
    }
    fputc('"', f);
}

static void json_lines(FILE *f, const char *text)
{
    const char *p = text;
    int first = 1;
    fputc('[', f);
    while (*p) {
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        char *tmp = (char *)malloc(len + 1);
        if (!tmp) break;
        memcpy(tmp, p, len);
        tmp[len] = '\0';
        if (!first) fputs(", ", f);
        json_str(f, tmp);
        free(tmp);
        first = 0;
        if (!nl) break;
        p = nl + 1;
    }
    fputc(']', f);
}

static int write_json(const Report *r, const char *ctx, const char *path)
{
    FILE *f = fopen(path, "wb");
    char now[32];
    if (!f) return -1;
    now_str(now, sizeof(now));
    fputs("{\n  \"aplicacao\": ", f);
    json_str(f, APP_NAME);
    fputs(",\n  \"versao\": ", f);
    json_str(f, APP_VERSION);
    fputs(",\n  \"gerado_em\": ", f);
    json_str(f, now);
    fputs(",\n  \"contexto\": ", f);
    json_lines(f, ctx);
    fputs(",\n  \"registros\": [\n", f);
    for (size_t i = 0; i < r->n; i++) {
        fprintf(f, "    {\"numero\": %zu, \"data\": ", i + 1);
        json_str(f, r->e[i].stamp);
        fputs(", \"operacao\": ", f);
        json_str(f, r->e[i].title);
        fputs(", \"resultado\": ", f);
        json_lines(f, r->e[i].body);
        fputs(i + 1 < r->n ? "},\n" : "}\n", f);
    }
    fputs("  ]\n}\n", f);
    return fclose(f) == 0 ? 0 : -1;
}

/* ------------------------------------------------------------------ */
/* PDF (gerado manualmente; fontes padrao Courier e Symbol)            */
/* Latin-1 sai em Courier; letras gregas saem na fonte Symbol.         */
/* ------------------------------------------------------------------ */

#define PDF_WRAP   78
#define PDF_LINES  52

typedef struct {
    char *s;
    int   bold;
} PdfLine;

typedef struct {
    PdfLine *v;
    size_t   n, cap;
} PdfLines;

static void pl_push(PdfLines *pl, const char *s, size_t len, int bold)
{
    if (pl->n == pl->cap) {
        size_t nc = pl->cap ? pl->cap * 2 : 64;
        PdfLine *p = (PdfLine *)realloc(pl->v, nc * sizeof(PdfLine));
        if (!p) return;
        pl->v = p;
        pl->cap = nc;
    }
    char *c = (char *)malloc(len + 1);
    if (!c) return;
    memcpy(c, s, len);
    c[len] = '\0';
    pl->v[pl->n].s = c;
    pl->v[pl->n].bold = bold;
    pl->n++;
}

/* quebra texto em linhas de ate PDF_WRAP codepoints, com recuo */
static void pl_wrap(PdfLines *pl, const char *text, const char *indent, int bold)
{
    size_t ind_len = strlen(indent);
    const char *p = text;
    for (;;) {
        const char *nl = strchr(p, '\n');
        const char *end = nl ? nl : p + strlen(p);
        const char *start = p;
        int width = PDF_WRAP - (int)ind_len;
        for (;;) {
            const char *q = start, *last_space = NULL;
            int count = 0;
            uint32_t cp;
            while (q < end && count < width) {
                int k = utf8_decode(q, &cp);
                if (k == 0) k = 1;
                if (*q == ' ') last_space = q;
                q += k;
                count++;
            }
            StrBuf sb;
            sb_init(&sb);
            if (q >= end) {
                sb_puts(&sb, indent);
                sb_printf(&sb, "%.*s", (int)(end - start), start);
                pl_push(pl, sb.s ? sb.s : "", sb.len, bold);
                sb_free(&sb);
                break;
            }
            const char *cut = (last_space && last_space > start) ? last_space : q;
            sb_puts(&sb, indent);
            sb_printf(&sb, "%.*s", (int)(cut - start), start);
            pl_push(pl, sb.s ? sb.s : "", sb.len, bold);
            sb_free(&sb);
            start = (cut == last_space) ? cut + 1 : cut;
        }
        if (!nl) break;
        p = nl + 1;
        if (!*p) break;
    }
}

static void pl_free(PdfLines *pl)
{
    for (size_t i = 0; i < pl->n; i++) free(pl->v[i].s);
    free(pl->v);
}

/* byte na fonte Symbol para letra grega, ou 0 */
static int greek_symbol(uint32_t cp)
{
    static const char lower[] = "abgdezhqiklmnxoprVstufcyw";   /* U+03B1..U+03C9 */
    static const char upper[] = "ABGDEZHQIKLMNXOPR?STUFCYW";   /* U+0391..U+03A9 */
    if (cp >= 0x3B1 && cp <= 0x3C9) return lower[cp - 0x3B1];
    if (cp >= 0x391 && cp <= 0x3A9 && cp != 0x3A2) return upper[cp - 0x391];
    return 0;
}

static void pdf_emit_text(StrBuf *sb, const char *s, int x, int y, int size, int bold)
{
    int base = bold ? 3 : 1;
    int cur = 0;
    int open = 0;
    uint32_t cp;

    if (!*s) return;
    sb_printf(sb, "BT %d %d Td ", x, y);
    while (*s) {
        int k = utf8_decode(s, &cp);
        if (k == 0) { k = 1; cp = '?'; }
        s += k;
        int font = base, ch;
        int g = greek_symbol(cp);
        if (g) { font = 2; ch = g; }
        else if (cp >= 32 && cp < 127) ch = (int)cp;
        else if (cp >= 0xA0 && cp <= 0xFF) ch = (int)cp;     /* Latin-1 = WinAnsi */
        else ch = '?';
        if (font != cur) {
            if (open) sb_puts(sb, ") Tj ");
            sb_printf(sb, "/F%d %d Tf (", font, size);
            cur = font;
            open = 1;
        }
        if (ch == '(' || ch == ')' || ch == '\\') { sb_putc(sb, '\\'); sb_putc(sb, (char)ch); }
        else if (ch < 32 || ch > 126) sb_printf(sb, "\\%03o", ch);
        else sb_putc(sb, (char)ch);
    }
    if (open) sb_puts(sb, ") Tj ");
    sb_puts(sb, "ET\n");
}

static int write_pdf(const Report *r, const char *ctx, const char *path)
{
    PdfLines pl = { NULL, 0, 0 };
    char now[32], tmp[160];
    now_str(now, sizeof(now));

    snprintf(tmp, sizeof(tmp), "%s - Relatorio", APP_NAME);
    pl_push(&pl, tmp, strlen(tmp), 1);
    snprintf(tmp, sizeof(tmp), "Gerado em: %s", now);
    pl_push(&pl, tmp, strlen(tmp), 0);
    pl_push(&pl, "", 0, 0);
    pl_push(&pl, "CONTEXTO", 8, 1);
    pl_wrap(&pl, ctx, "  ", 0);
    pl_push(&pl, "", 0, 0);
    pl_push(&pl, "RESULTADOS", 10, 1);
    pl_push(&pl, "", 0, 0);
    for (size_t i = 0; i < r->n; i++) {
        snprintf(tmp, sizeof(tmp), "[%zu] %s (%s)", i + 1, r->e[i].title, r->e[i].stamp);
        pl_wrap(&pl, tmp, "", 1);
        pl_wrap(&pl, r->e[i].body, "    ", 0);
        pl_push(&pl, "", 0, 0);
    }
    snprintf(tmp, sizeof(tmp), "Total de registros: %zu", r->n);
    pl_push(&pl, tmp, strlen(tmp), 0);

    size_t pages = (pl.n + PDF_LINES - 1) / PDF_LINES;
    if (pages == 0) pages = 1;
    size_t nobj = 5 + 2 * pages;
    long *off = (long *)calloc(nobj + 1, sizeof(long));
    FILE *f = fopen(path, "wb");
    if (!f || !off) { if (f) fclose(f); free(off); pl_free(&pl); return -1; }

    fputs("%PDF-1.4\n", f);
    fwrite("%\xE2\xE3\xCF\xD3\n", 1, 6, f);

    off[1] = ftell(f);
    fputs("1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n", f);

    off[2] = ftell(f);
    fputs("2 0 obj\n<< /Type /Pages /Kids [", f);
    for (size_t i = 0; i < pages; i++) fprintf(f, "%zu 0 R ", 7 + 2 * i);
    fprintf(f, "] /Count %zu >>\nendobj\n", pages);

    off[3] = ftell(f);
    fputs("3 0 obj\n<< /Type /Font /Subtype /Type1 /BaseFont /Courier /Encoding /WinAnsiEncoding >>\nendobj\n", f);
    off[4] = ftell(f);
    fputs("4 0 obj\n<< /Type /Font /Subtype /Type1 /BaseFont /Symbol >>\nendobj\n", f);
    off[5] = ftell(f);
    fputs("5 0 obj\n<< /Type /Font /Subtype /Type1 /BaseFont /Courier-Bold /Encoding /WinAnsiEncoding >>\nendobj\n", f);

    for (size_t pg = 0; pg < pages; pg++) {
        StrBuf c;
        sb_init(&c);
        for (size_t j = 0; j < PDF_LINES; j++) {
            size_t idx = pg * PDF_LINES + j;
            if (idx >= pl.n) break;
            pdf_emit_text(&c, pl.v[idx].s, 50, 800 - (int)j * 14, 10, pl.v[idx].bold);
        }
        snprintf(tmp, sizeof(tmp), "Pagina %zu de %zu", pg + 1, pages);
        pdf_emit_text(&c, tmp, 250, 30, 8, 0);

        size_t cid = 6 + 2 * pg, pid = 7 + 2 * pg;
        off[cid] = ftell(f);
        fprintf(f, "%zu 0 obj\n<< /Length %zu >>\nstream\n", cid, c.len);
        if (c.len) fwrite(c.s, 1, c.len, f);
        fputs("endstream\nendobj\n", f);
        sb_free(&c);

        off[pid] = ftell(f);
        fprintf(f, "%zu 0 obj\n<< /Type /Page /Parent 2 0 R /MediaBox [0 0 595 842] "
                   "/Resources << /Font << /F1 3 0 R /F2 4 0 R /F3 5 0 R >> >> "
                   "/Contents %zu 0 R >>\nendobj\n", pid, cid);
    }

    long xref = ftell(f);
    fprintf(f, "xref\n0 %zu\n0000000000 65535 f \n", nobj + 1);
    for (size_t i = 1; i <= nobj; i++) fprintf(f, "%010ld 00000 n \n", off[i]);
    fprintf(f, "trailer\n<< /Size %zu /Root 1 0 R >>\nstartxref\n%ld\n%%%%EOF\n", nobj + 1, xref);

    free(off);
    pl_free(&pl);
    return fclose(f) == 0 ? 0 : -1;
}

/* ------------------------------------------------------------------ */

int export_write(ExportFormat f, const Report *r, const char *context, const char *path)
{
    switch (f) {
        case FMT_TXT:  return write_txt(r, context, path);
        case FMT_CSV:  return write_csv(r, context, path);
        case FMT_XLSX: return write_xlsx(r, context, path);
        case FMT_HTML: return write_html(r, context, path);
        case FMT_JSON: return write_json(r, context, path);
        case FMT_PDF:  return write_pdf(r, context, path);
        default:       return -1;
    }
}
