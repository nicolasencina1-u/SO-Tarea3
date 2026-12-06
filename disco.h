#ifndef DISCO_H
#define DISCO_H

#include "configuracion.h"
#include <stdio.h>
#include <unistd.h>
#include <time.h>
#include <stdint.h>

// Max bloques para dibujar mapa
#define MAX_BLOQUES_MAPA 128

struct Bitmap {
    uint8_t *bits;
    int bloques;
};

struct Disco {
    int total_bloques;
    int tam_bloque; // bytes
    int bloques_bitmap;
    int libres;

    struct Bitmap *bitmap;
    int *siguiente; // Puntero a siguiente bloque (asig. enlazada)
};

struct Bitmap *crear_bitmap(int bloques);
void free_bitmap(struct Bitmap *bm);
int get(struct Bitmap *bm, int i);
void set(struct Bitmap *bm, int i);
void clear(struct Bitmap *bm, int i);

int calcular_total_bloques(int disk_size, int block_size);
int calcular_bloques_bitmap(int total_bloques, int block_size);

void inicializar_disco(struct Disco *d, const struct Config *config);
void free_disco(struct Disco *d);
void reservar_bloque(struct Disco *d, int i);
void liberar_bloque(struct Disco *d, int i);

int buscar_libre(const struct Disco *d, int desde);
int buscar_hueco(const struct Disco *d, int cantidad);
void contar_huecos(const struct Disco *d, int *cantidad, int *mayor);
double fragmentacion_externa(const struct Disco *d);

void print_resumen_disco(const struct Disco *d);
void print_fragmentacion(const struct Disco *d);
void print_mapa(const struct Disco *d);

#endif
