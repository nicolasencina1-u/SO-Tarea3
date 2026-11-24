#ifndef CONFIGURACION_H
#define CONFIGURACION_H

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <sysexits.h>
extern int LOG;
extern int DEBUG;

// Tipo de asignacion
#define CONTIGUO 0
#define INDEXADO 1
#define ENLAZADO 2

struct Config {
    int disk_size;
    int block_size;
    int asignacion;
    int min_file_size;
    int max_file_size;
    unsigned int seed;
    int start_delay;
};

void inicializar_config(struct Config *config);
void read_config(char *archivo, struct Config *config);

#endif
