#include "disco.h"
#include "sa.h"

void leer_bloque(FILE *fp, unsigned short num_bloque, void *bufer) {
    fseek(fp, (long)num_bloque * TAM_BLOQUE, SEEK_SET);
    fread(bufer, TAM_BLOQUE, 1, fp);
}

void escribir_bloque(FILE *fp, unsigned short num_bloque, const void *bufer) {
    fseek(fp, (long)num_bloque * TAM_BLOQUE, SEEK_SET);
    fwrite(bufer, TAM_BLOQUE, 1, fp);
}

int obtener_bit(const unsigned char *mapa_bits, unsigned short indice_bit) {
    return (mapa_bits[indice_bit / 8] >> (indice_bit % 8)) & 1;
}

void establecer_bit(unsigned char *mapa_bits, unsigned short indice_bit, int valor) {
    if (valor) {
        mapa_bits[indice_bit / 8] |= (unsigned char)(1 << (indice_bit % 8));
    } else {
        mapa_bits[indice_bit / 8] &= (unsigned char)(~(1 << (indice_bit % 8)));
    }
}

unsigned short asignar_bloque(unsigned char *mapa_bits, unsigned short total_bloques) {
    unsigned short i;
    for (i = INICIO_DATOS; i < total_bloques; i++) {
        if (obtener_bit(mapa_bits, i) == 0) {
            establecer_bit(mapa_bits, i, 1);
            return i;
        }
    }
    return 0; /* Disco lleno */
}
