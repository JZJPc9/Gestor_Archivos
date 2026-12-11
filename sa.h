#ifndef SA_H
#define SA_H

#define TAM_BLOQUE 1024
#define INICIO_MAPA_BITS 1
#define BLOQUES_MAPA_BITS 8
#define INICIO_TABLA_NODOS 9
#define BLOQUES_TABLA_NODOS 16
#define INICIO_DATOS 25

#define PUNTEROS_DIRECTOS 10
#define PUNTEROS_INDIRECTOS 512 /* 1024 bytes / 2 bytes por puntero = 512 bloques */
#define MAX_NOMBRE_ARCHIVO 32

/* Bloque 0: MBR / Superbloque */
typedef struct {
    unsigned long tam_disco_bytes;
    unsigned short total_bloques;
    unsigned short tam_bloque;
    unsigned short primer_bloque_nodos;
    unsigned short primer_bloque_datos;
    char nombre_raiz[4]; /* "/" */
} SuperBloque;

/* Estructura de Nodo-I (64 bytes exactos) */
typedef struct {
    char nombre[MAX_NOMBRE_ARCHIVO];            /* 32 bytes */
    unsigned long tamano;                       /*  4 bytes */
    unsigned short activo;                      /*  2 bytes */
    unsigned short directos[PUNTEROS_DIRECTOS]; /* 20 bytes */
    unsigned short indirecto_simple;            /*  2 bytes */
    char relleno[4];                            /*  4 bytes para alinear a 64B */
} NodoI;

#define NODOS_POR_BLOQUE (TAM_BLOQUE / sizeof(NodoI))
#define MAX_ARCHIVOS (BLOQUES_TABLA_NODOS * NODOS_POR_BLOQUE)

#endif /* SA_H */
