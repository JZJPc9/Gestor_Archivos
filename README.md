# Gestor de Archivos

El programa permite formatear discos, copiar archivos, listar su contenido y eliminar archivos almacenados.

## Requisitos

Para compilar y ejecutar el proyecto se necesita:

- Sistema operativo Linux.
- Compilador GCC (GNU Compiler Collection).
- Terminal de comandos.

## Compilación

```bash
gcc principal.c comandos.c disco.c -o gestor
```

## Ejecución

```bash
./gestor
```

## Comandos disponibles

El programa cuenta con los siguientes comandos para administrar los archivos y discos:

### 1. Formatear disco

```bash
./gestor formatear -t <tamano_MB> <nombre.disc>
```
### 2. Copiar archivos

```bash
./gestor copiar [rv|vr] <origen> <destino> <nombre.disc>
```

### 3. Listar archivos

```bash
./gestor listar <nombre.disc>
```

### 4. Borrar archivos

```bash
./gestor borrar <archivo> <nombre.disc>
```

## Integrantes del equipo

1. **Cruz Trujillo Javier**
2. **Martínez Osorio Cristian Emmanuel**
3. **Jiménez Zea Juan Pablo**

---

**Proyecto académico — Sistemas Operativos**
