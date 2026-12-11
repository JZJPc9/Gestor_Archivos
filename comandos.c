#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "comandos.h"
#include "disco.h"
#include "sa.h"

/* 1. formatear -t <MB> <nombre.disc> */
void cmd_formatear(int tam_mb, const char *nombre_disco) {
    FILE *fp;
    SuperBloque sb;
    unsigned char bloque_cero[TAM_BLOQUE];
    unsigned char mapa_bits[BLOQUES_MAPA_BITS * TAM_BLOQUE];
    unsigned long total_bytes;
    unsigned short total_bloques, i;

    if (tam_mb < 1 || tam_mb > 64) {
        printf("Error: El tamano debe estar entre 1 MB y 64 MB (limite de 16 bits).\n");
        return;
    }

    total_bytes = (unsigned long)tam_mb * 1024UL * 1024UL;
    total_bloques = (unsigned short)(total_bytes / TAM_BLOQUE);

    fp = fopen(nombre_disco, "wb+");
    if (!fp) {
        printf("Error: No se pudo crear el archivo de disco '%s'.\n", nombre_disco);
        return;
    }

    memset(bloque_cero, 0, TAM_BLOQUE);
    for (i = 0; i < total_bloques; i++) {
        fwrite(bloque_cero, TAM_BLOQUE, 1, fp);
    }

    /* Configurar MBR / Superbloque */
    memset(&sb, 0, sizeof(SuperBloque));
    sb.tam_disco_bytes = total_bytes;
    sb.total_bloques = total_bloques;
    sb.tam_bloque = TAM_BLOQUE;
    sb.primer_bloque_nodos = INICIO_TABLA_NODOS;
    sb.primer_bloque_datos = INICIO_DATOS;
    strcpy(sb.nombre_raiz, "/");

    memset(bloque_cero, 0, TAM_BLOQUE);
    memcpy(bloque_cero, &sb, sizeof(SuperBloque));
    escribir_bloque(fp, 0, bloque_cero);

    /* Marcar bloques del sistema (0..24) como ocupados en el mapa de bits */
    memset(mapa_bits, 0, sizeof(mapa_bits));
    for (i = 0; i < INICIO_DATOS; i++) {
        establecer_bit(mapa_bits, i, 1);
    }
    for (i = 0; i < BLOQUES_MAPA_BITS; i++) {
        escribir_bloque(fp, (unsigned short)(INICIO_MAPA_BITS + i), mapa_bits + (i * TAM_BLOQUE));
    }

    fclose(fp);
    printf("Disco '%s' formateado con exito (%d MB, %u bloques de 1 KB, raiz '/').\n",
           nombre_disco, tam_mb, total_bloques);
}

/* 2. copiar [rv|vr] <origen> <destino> <nombre.disc> */
void cmd_copiar(const char *modo, const char *origen, const char *destino, const char *nombre_disco) {
    FILE *fp, *fp_ext;
    SuperBloque sb;
    unsigned char bufer[TAM_BLOQUE];
    unsigned char mapa_bits[BLOQUES_MAPA_BITS * TAM_BLOQUE];
    NodoI nodos[MAX_ARCHIVOS];
    unsigned short i;

    fp = fopen(nombre_disco, "rb+");
    if (!fp) {
        printf("Error: No se puede abrir el disco '%s'.\n", nombre_disco);
        return;
    }

    leer_bloque(fp, 0, bufer);
    memcpy(&sb, bufer, sizeof(SuperBloque));

    /* Cargar Mapa de Bits y Tabla de Nodos-I */
    for (i = 0; i < BLOQUES_MAPA_BITS; i++) {
        leer_bloque(fp, (unsigned short)(INICIO_MAPA_BITS + i), mapa_bits + (i * TAM_BLOQUE));
    }
    for (i = 0; i < BLOQUES_TABLA_NODOS; i++) {
        leer_bloque(fp, (unsigned short)(INICIO_TABLA_NODOS + i),
                    ((unsigned char *)nodos) + (i * TAM_BLOQUE));
    }

    if (strcmp(modo, "rv") == 0) {
        /* REAL -> VIRTUAL */
        unsigned long tam_archivo, bytes_restantes, por_leer;
        unsigned short bloques_necesarios, idx_b, nuevo_bloque;
        unsigned short tabla_indirecta[PUNTEROS_INDIRECTOS];
        int nodo_libre = -1;

        fp_ext = fopen(origen, "rb");
        if (!fp_ext) {
            printf("Error: No existe el archivo real '%s'.\n", origen);
            fclose(fp);
            return;
        }

        fseek(fp_ext, 0, SEEK_END);
        tam_archivo = (unsigned long)ftell(fp_ext);
        fseek(fp_ext, 0, SEEK_SET);

        bloques_necesarios = (unsigned short)((tam_archivo + TAM_BLOQUE - 1) / TAM_BLOQUE);
        if (bloques_necesarios > PUNTEROS_DIRECTOS + PUNTEROS_INDIRECTOS) {
            printf("Error: El archivo excede el limite maximo (522 KB).\n");
            fclose(fp_ext);
            fclose(fp);
            return;
        }

        for (i = 0; i < MAX_ARCHIVOS; i++) {
            if (nodos[i].activo && strcmp(nodos[i].nombre, destino) == 0) {
                printf("Error: Ya existe '%s' en '/'. Borralo primero.\n", destino);
                fclose(fp_ext);
                fclose(fp);
                return;
            }
            if (!nodos[i].activo && nodo_libre == -1) {
                nodo_libre = (int)i;
            }
        }

        if (nodo_libre == -1) {
            printf("Error: Tabla de Nodos-I llena.\n");
            fclose(fp_ext);
            fclose(fp);
            return;
        }

        memset(&nodos[nodo_libre], 0, sizeof(NodoI));
        strncpy(nodos[nodo_libre].nombre, destino, MAX_NOMBRE_ARCHIVO - 1);
        nodos[nodo_libre].tamano = tam_archivo;
        nodos[nodo_libre].activo = 1;
        memset(tabla_indirecta, 0, sizeof(tabla_indirecta));

        bytes_restantes = tam_archivo;
        for (idx_b = 0; idx_b < bloques_necesarios; idx_b++) {
            nuevo_bloque = asignar_bloque(mapa_bits, sb.total_bloques);
            if (nuevo_bloque == 0) {
                printf("Error: Espacio insuficiente en el disco virtual.\n");
                fclose(fp_ext);
                fclose(fp);
                return;
            }

            if (idx_b < PUNTEROS_DIRECTOS) {
                nodos[nodo_libre].directos[idx_b] = nuevo_bloque;
            } else {
                if (nodos[nodo_libre].indirecto_simple == 0) {
                    unsigned short blq_ind = asignar_bloque(mapa_bits, sb.total_bloques);
                    if (blq_ind == 0) {
                        printf("Error: Sin espacio para bloque indirecto.\n");
                        fclose(fp_ext);
                        fclose(fp);
                        return;
                    }
                    nodos[nodo_libre].indirecto_simple = blq_ind;
                }
                tabla_indirecta[idx_b - PUNTEROS_DIRECTOS] = nuevo_bloque;
            }

            memset(bufer, 0, TAM_BLOQUE);
            por_leer = (bytes_restantes > TAM_BLOQUE) ? TAM_BLOQUE : bytes_restantes;
            fread(bufer, 1, por_leer, fp_ext);
            escribir_bloque(fp, nuevo_bloque, bufer);
            bytes_restantes -= por_leer;
        }

        if (nodos[nodo_libre].indirecto_simple != 0) {
            escribir_bloque(fp, nodos[nodo_libre].indirecto_simple, tabla_indirecta);
        }

        /* Guardar metadatos actualizados */
        for (i = 0; i < BLOQUES_MAPA_BITS; i++) {
            escribir_bloque(fp, (unsigned short)(INICIO_MAPA_BITS + i), mapa_bits + (i * TAM_BLOQUE));
        }
        for (i = 0; i < BLOQUES_TABLA_NODOS; i++) {
            escribir_bloque(fp, (unsigned short)(INICIO_TABLA_NODOS + i),
                            ((unsigned char *)nodos) + (i * TAM_BLOQUE));
        }

        fclose(fp_ext);
        printf("Copiado (Real -> Virtual): '%s' -> '/%s' (%lu bytes).\n", origen, destino, tam_archivo);

    } else if (strcmp(modo, "vr") == 0) {
        /* VIRTUAL -> REAL */
        int encontrado = -1;
        unsigned long bytes_restantes, por_escribir;
        unsigned short bloques_necesarios, idx_b, bloque_objetivo;
        unsigned short tabla_indirecta[PUNTEROS_INDIRECTOS];

        for (i = 0; i < MAX_ARCHIVOS; i++) {
            if (nodos[i].activo && strcmp(nodos[i].nombre, origen) == 0) {
                encontrado = (int)i;
                break;
            }
        }

        if (encontrado == -1) {
            printf("Error: No se encontro '/%s' en el disco virtual.\n", origen);
            fclose(fp);
            return;
        }

        fp_ext = fopen(destino, "wb");
        if (!fp_ext) {
            printf("Error: No se pudo crear el archivo destino '%s'.\n", destino);
            fclose(fp);
            return;
        }

        if (nodos[encontrado].indirecto_simple != 0) {
            leer_bloque(fp, nodos[encontrado].indirecto_simple, tabla_indirecta);
        }

        bytes_restantes = nodos[encontrado].tamano;
        bloques_necesarios = (unsigned short)((bytes_restantes + TAM_BLOQUE - 1) / TAM_BLOQUE);

        for (idx_b = 0; idx_b < bloques_necesarios; idx_b++) {
            if (idx_b < PUNTEROS_DIRECTOS) {
                bloque_objetivo = nodos[encontrado].directos[idx_b];
            } else {
                bloque_objetivo = tabla_indirecta[idx_b - PUNTEROS_DIRECTOS];
            }

            leer_bloque(fp, bloque_objetivo, bufer);
            por_escribir = (bytes_restantes > TAM_BLOQUE) ? TAM_BLOQUE : bytes_restantes;
            fwrite(bufer, 1, por_escribir, fp_ext);
            bytes_restantes -= por_escribir;
        }

        fclose(fp_ext);
        printf("Copiado (Virtual -> Real): '/%s' -> '%s' (%lu bytes).\n",
               origen, destino, nodos[encontrado].tamano);
    } else {
        printf("Error: Modo invalido '%s'. Use 'rv' o 'vr'.\n", modo);
    }

    fclose(fp);
}

/* 3. listar <nombre.disc> */
void cmd_listar(const char *nombre_disco) {
    FILE *fp;
    SuperBloque sb;
    unsigned char bufer[TAM_BLOQUE];
    NodoI nodos[MAX_ARCHIVOS];
    unsigned short i;
    int contador = 0;

    fp = fopen(nombre_disco, "rb");
    if (!fp) {
        printf("Error: No se puede abrir '%s'.\n", nombre_disco);
        return;
    }

    leer_bloque(fp, 0, bufer);
    memcpy(&sb, bufer, sizeof(SuperBloque));

    for (i = 0; i < BLOQUES_TABLA_NODOS; i++) {
        leer_bloque(fp, (unsigned short)(INICIO_TABLA_NODOS + i),
                    ((unsigned char *)nodos) + (i * TAM_BLOQUE));
    }

    printf("\nContenido del directorio raiz '%s' en '%s':\n", sb.nombre_raiz, nombre_disco);
    printf("%-5s %-32s %-12s %-10s\n", "INODO", "NOMBRE", "TAMANO (B)", "INDIRECTO");
    printf("---------------------------------------------------------------\n");

    for (i = 0; i < MAX_ARCHIVOS; i++) {
        if (nodos[i].activo) {
            printf("%-5u %-32s %-12lu %-10s\n",
                   i,
                   nodos[i].nombre,
                   nodos[i].tamano,
                   (nodos[i].indirecto_simple != 0) ? "Si" : "No");
            contador++;
        }
    }

    if (contador == 0) {
        printf("(Directorio vacio)\n");
    }
    printf("---------------------------------------------------------------\n");
    printf("Total: %d archivo(s).\n\n", contador);

    fclose(fp);
}

/* 4. borrar <archivo> <nombre.disc> */
void cmd_borrar(const char *nombre_archivo, const char *nombre_disco) {
    FILE *fp;
    unsigned char mapa_bits[BLOQUES_MAPA_BITS * TAM_BLOQUE];
    NodoI nodos[MAX_ARCHIVOS];
    unsigned short i, idx_b;
    int encontrado = -1;

    fp = fopen(nombre_disco, "rb+");
    if (!fp) {
        printf("Error: No se puede abrir '%s'.\n", nombre_disco);
        return;
    }

    for (i = 0; i < BLOQUES_MAPA_BITS; i++) {
        leer_bloque(fp, (unsigned short)(INICIO_MAPA_BITS + i), mapa_bits + (i * TAM_BLOQUE));
    }
    for (i = 0; i < BLOQUES_TABLA_NODOS; i++) {
        leer_bloque(fp, (unsigned short)(INICIO_TABLA_NODOS + i),
                    ((unsigned char *)nodos) + (i * TAM_BLOQUE));
    }

    for (i = 0; i < MAX_ARCHIVOS; i++) {
        if (nodos[i].activo && strcmp(nodos[i].nombre, nombre_archivo) == 0) {
            encontrado = (int)i;
            break;
        }
    }

    if (encontrado == -1) {
        printf("Error: El archivo '/%s' no existe.\n", nombre_archivo);
        fclose(fp);
        return;
    }

    /* Liberar bloques directos */
    for (idx_b = 0; idx_b < PUNTEROS_DIRECTOS; idx_b++) {
        if (nodos[encontrado].directos[idx_b] != 0) {
            establecer_bit(mapa_bits, nodos[encontrado].directos[idx_b], 0);
        }
    }

    /* Liberar bloques del indirecto simple y el propio bloque indirecto */
    if (nodos[encontrado].indirecto_simple != 0) {
        unsigned short tabla_indirecta[PUNTEROS_INDIRECTOS];
        leer_bloque(fp, nodos[encontrado].indirecto_simple, tabla_indirecta);
        for (idx_b = 0; idx_b < PUNTEROS_INDIRECTOS; idx_b++) {
            if (tabla_indirecta[idx_b] != 0) {
                establecer_bit(mapa_bits, tabla_indirecta[idx_b], 0);
            }
        }
        establecer_bit(mapa_bits, nodos[encontrado].indirecto_simple, 0);
    }

    /* Limpiar Nodo-I */
    memset(&nodos[encontrado], 0, sizeof(NodoI));

    /* Persistir cambios */
    for (i = 0; i < BLOQUES_MAPA_BITS; i++) {
        escribir_bloque(fp, (unsigned short)(INICIO_MAPA_BITS + i), mapa_bits + (i * TAM_BLOQUE));
    }
    for (i = 0; i < BLOQUES_TABLA_NODOS; i++) {
        escribir_bloque(fp, (unsigned short)(INICIO_TABLA_NODOS + i),
                        ((unsigned char *)nodos) + (i * TAM_BLOQUE));
    }

    fclose(fp);
    printf("Archivo '/%s' eliminado correctamente.\n", nombre_archivo);
}
