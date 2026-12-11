#ifndef DISCO_H
#define DISCO_H

#include <stdio.h>

void leer_bloque(FILE *fp, unsigned short num_bloque, void *bufer);
void escribir_bloque(FILE *fp, unsigned short num_bloque, const void *bufer);

int obtener_bit(const unsigned char *mapa_bits, unsigned short indice_bit);
void establecer_bit(unsigned char *mapa_bits, unsigned short indice_bit, int valor);
unsigned short asignar_bloque(unsigned char *mapa_bits, unsigned short total_bloques);

#endif /* DISCO_H */
