/* logger.h - registro (log) em arquivo */
#ifndef LOGGER_H
#define LOGGER_H

typedef enum { LOG_INFO, LOG_WARN, LOG_ERROR } LogLevel;

/* Abre o arquivo de log (modo append). Retorna 0 em sucesso. */
int  log_init(const char *path);
void log_close(void);
void log_write(LogLevel lvl, const char *fmt, ...);
/* Imprime as ultimas n linhas do log na saida padrao. */
void log_print_tail(int n);

#endif
