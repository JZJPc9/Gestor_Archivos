#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "comandos.h"

void mostrar_uso(const char *prog) {
    printf("Uso:\n");
    printf("  %s formatear -t <tamano_MB> <nombre.disc>\n", prog);
    printf("  %s copiar [rv|vr] <origen> <destino> <nombre.disc>\n", prog);
    printf("  %s listar <nombre.disc>\n", prog);
    printf("  %s borrar <archivo> <nombre.disc>\n", prog);
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        mostrar_uso(argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "formatear") == 0) {
        if (argc != 5 || strcmp(argv[2], "-t") != 0) {
            mostrar_uso(argv[0]);
            return 1;
        }
        cmd_formatear(atoi(argv[3]), argv[4]);

    } else if (strcmp(argv[1], "copiar") == 0) {
        if (argc != 6) {
            mostrar_uso(argv[0]);
            return 1;
        }
        cmd_copiar(argv[2], argv[3], argv[4], argv[5]);

    } else if (strcmp(argv[1], "listar") == 0) {
        if (argc != 3) {
            mostrar_uso(argv[0]);
            return 1;
        }
        cmd_listar(argv[2]);

    } else if (strcmp(argv[1], "borrar") == 0) {
        if (argc != 4) {
            mostrar_uso(argv[0]);
            return 1;
        }
        cmd_borrar(argv[2], argv[3]);

    } else {
        printf("Comando desconocido: '%s'\n", argv[1]);
        mostrar_uso(argv[0]);
        return 1;
    }

    return 0;
}
