#ifndef ASIGNACION_H
#define ASIGNACION_H

#include "disco.h"

// Cantidad maxima de bloques que se listan al imprimir un archivo
#define MAX_BLOQUES_LISTA 16

// Resultado de crear un archivo
#define CREAR_OK 0
#define CREAR_SIN_ESPACIO 1
#define CREAR_FRAGMENTADO 2  // (contiguo)

struct Archivo {
    int id;
    int tamano; // KB
    int num_bloques; // Datos

    // Contiguo
    int inicio;
    int fin;

    // Enlazado
    int primero;

    // Indexado
    int nivel;        // puntero a 1: directo / 2: bloques indice
    int bloque_raiz;
    int num_indices;  // Bloques indice de 2do nivel
    int *indices;     // Contenido de la raiz en nivel 2
    int *datos;
};

struct Tabla {
    struct Archivo *archivos;
    int total;
    int capacidad;
    int siguiente_id;
};

void inicializar_tabla(struct Tabla *t);
void free_tabla(struct Tabla *t);

int crear_archivo(struct Disco *d, struct Tabla *t, int asignacion, int tamano);
void eliminar_archivo(struct Disco *d, struct Tabla *t, int asignacion, int idx);

int acceder_archivo(const struct Disco *d, const struct Archivo *a, int asignacion, int posicion, int *logico, int *fisico);
void calcular_espacio(const struct Disco *d, const struct Tabla *t, int asignacion, long long *overhead, long long *interna);

void print_archivo(const struct Disco *d, const struct Archivo *a, int asignacion);
void print_tabla(const struct Disco *d, const struct Tabla *t, int asignacion);

#endif