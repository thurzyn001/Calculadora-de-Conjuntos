/* main.c */
#include <stdio.h>

#include "common.h"
#include "logger.h"
#include "menus.h"
#include "platform.h"

int main(void)
{
    Session s;

    platform_init();
    platform_mkdir("logs");
    platform_mkdir(EXPORT_DIR);
    if (log_init(LOG_PATH) != 0)
        printf("[AVISO] Nao foi possivel abrir o arquivo de log (%s).\n", LOG_PATH);

    session_init(&s);
    menu_main(&s);
    session_free(&s);
    log_close();
    printf("\nEncerrado.\n");
    return 0;
}
