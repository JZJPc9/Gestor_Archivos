#ifndef COMANDOS_H
#define COMANDOS_H

void cmd_formatear(int tam_mb, const char *nombre_disco);
void cmd_copiar(const char *modo, const char *origen, const char *destino, const char *nombre_disco);
void cmd_listar(const char *nombre_disco);
void cmd_borrar(const char *nombre_archivo, const char *nombre_disco);

#endif /* COMANDOS_H */
