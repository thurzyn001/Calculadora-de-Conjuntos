/* export.h - exportacao do relatorio para TXT, CSV, HTML, JSON e PDF */
#ifndef EXPORT_H
#define EXPORT_H

#include <stddef.h>
#include "report.h"

typedef enum { FMT_TXT, FMT_CSV, FMT_XLSX, FMT_HTML, FMT_JSON, FMT_PDF, FMT_COUNT } ExportFormat;

const char *export_extension(ExportFormat f);
const char *export_name(ExportFormat f);

/* Grava o relatorio em path. context descreve os conjuntos em uso.
   Retorna 0 em sucesso. */
int export_write(ExportFormat f, const Report *r, const char *context, const char *path);

/* Monta EXPORT_DIR/relatorio_AAAAMMDD_HHMMSS.ext em out. */
void export_make_path(ExportFormat f, char *out, size_t n);

#endif
