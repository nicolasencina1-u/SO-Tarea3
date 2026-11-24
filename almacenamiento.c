#include "disco.h"

int LOG = 1; // Imprimir creacion y eliminacion de archivos + stats
int DEBUG = 0;

int main(int argc, char *argv[]) {
    if (DEBUG) { printf("!   DEBUG\n"); }
    struct Config config;
    inicializar_config(&config);
    char* f = "";

    if (argc == 2) { f = argv[1]; }
    else if (argc > 2) {
        fprintf(stderr, "Uso: %s [config.txt]\n", argv[0]);
        exit(EX_USAGE);
    }
    
    if (DEBUG) { printf("!   file = %s\n", f); }
    read_config(f, &config);

    exit(EX_OK);
}
