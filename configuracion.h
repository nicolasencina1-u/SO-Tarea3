#ifndef CONFIGURACION_H
#define CONFIGURACION_H

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <stdio.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sysexits.h>

extern int LOG;
extern int DEBUG;

#define TAM_PUNTERO 4 // Bytes por puntero

#define LIMITE_KB (INT_MAX / 1024)

// Tipo de asignacion
#define CONTIGUO 0
#define ENLAZADO 1
#define INDEXADO 2

struct Config {
    int disk_size;      // MB
    int block_size;     // KB
    int asignacion;
    int min_file_size;  // KB
    int max_file_size;  // KB
    int start_delay;    // ms
    int create_delay;   // ms
    int delete_delay;   // ms
    int access_delay;   // ms
    unsigned int seed;
};

void inicializar_config(struct Config *config);
void read_config(char *archivo, struct Config *config);

#endif
