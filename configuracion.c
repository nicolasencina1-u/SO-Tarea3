#include "configuracion.h"

void read_config(char *archivo, struct Config *config) {
    char *str = NULL;
    size_t size = 0;

    if (strcmp(archivo, "") != 0) {
        FILE *f = fopen(archivo, "r");
        if (f == NULL) {
            perror("Error al leer el archivo de configuracion");
            exit(EX_USAGE);
        }
        if (DEBUG) { printf("!   Archivo %s: abierto\n", archivo); }

        while (getline(&str, &size, f) != -1) {
            char *temp_str = str;
            char *param = strsep(&temp_str, "=");
            if (DEBUG) { printf("!   param = %s\n", param); }
            char *val = strsep(&temp_str, "=");
            if (DEBUG) { printf("!   val = %s", val); }

            // Ignorar lineas en blanco
            if (val == NULL) {
                if (!str[strspn(str, " \t\r\n")] == '\0') {
                    fprintf(stderr, "[WARNING] Linea de configuracion invalida: '%s'\n", param);
                }
                continue;
            }
            val[strcspn(val, "\r\n")] = '\0';

            if (strcmp(param, "disk_size") == 0) {
                config->disk_size = atoi(val);
                if (config->disk_size <= 0) {
                    fprintf(stderr, "Archivo de configuracion: 'disk_size' debe ser un entero mayor a 0\n");
                    exit(EX_USAGE);
                }
                if (DEBUG) { printf("!     disk_size = %d\n", config->disk_size); }

            } else if (strcmp(param, "block_size") == 0) {
                config->block_size = atoi(val);
                if (config->block_size <= 0) {
                    fprintf(stderr, "Archivo de configuracion: 'block_size' debe ser un entero mayor a 0\n");
                    exit(EX_USAGE);
                }
                if (DEBUG) { printf("!     block_size = %d\n", config->block_size); }

            } else if (strcmp(param, "asignacion") == 0) {
                config->asignacion = atoi(val);
                if (config->asignacion <= 0) {
                    fprintf(stderr, "Archivo de configuracion: 'asignacion' debe ser un entero mayor a 0\n");
                    exit(EX_USAGE);
                }
                if (DEBUG) { printf("!     asignacion = %d\n", config->asignacion); }

            } else if (strcmp(param, "min_file_size") == 0) {
                config->min_file_size = atoi(val);
                if (config->min_file_size < 0) {
                    fprintf(stderr, "Archivo de configuracion: 'min_file_size' debe ser un entero mayor o igual a 0\n");
                    exit(EX_USAGE);
                }
                if (DEBUG) { printf("!     min_file_size = %d\n", config->min_file_size); }

            } else if (strcmp(param, "max_file_size") == 0) {
                config->max_file_size = atoi(val);
                if (config->max_file_size <= 0) {
                    fprintf(stderr, "Archivo de configuracion: 'max_file_size' debe ser un entero mayor a 0\n");
                    exit(EX_USAGE);
                }
                if (DEBUG) { printf("!     max_file_size = %d\n", config->max_file_size); }

            } else if (strcmp(param, "seed") == 0) {
                unsigned int semilla = 0;
                for (char *c = val; isdigit((unsigned char)*c); c++) {
                    semilla = semilla * 10 + (unsigned int)(*c - '0');
                }
                config->seed = semilla;
                if (DEBUG) { printf("!     seed = %u\n", config->seed); }

            } else if (strcmp(param, "debug") == 0) {
                DEBUG = atoi(val);
                if (DEBUG != 0 && DEBUG != 1) {
                    DEBUG = 0;
                }
                if (DEBUG) { printf("!     debug = %d\n", DEBUG); }

            } else if (strcmp(param, "start_delay") == 0) {
                config->start_delay = atoi(val);
                if (config->start_delay < 0) {
                    fprintf(stderr, "Archivo de configuracion: 'start_delay' debe ser un entero mayor a 0\n");
                    exit(EX_USAGE);
                }
                if (DEBUG) { printf("!     start_delay = %d\n", config->start_delay); }

            } else {
                fprintf(stderr, "[WARNING] Parametro de configuracion '%s' inexistente con valor '%s'\n", param, val);
            }
        }

        free(str);
        fclose(f);

        if (config->max_file_size < config->min_file_size) {
            fprintf(stderr, "Archivo de configuracion: 'max_file_size' debe ser un entero mayor o igual a 'min_file_size'\n");
            exit(EX_USAGE);
        }
    }

    while (config->disk_size == -1) {
        printf("Tamaño de Disco (MB): ");
        getline(&str, &size, stdin);
        config->disk_size = atoi(str);
        if (config->disk_size <= 0) {
            fprintf(stderr, "[WARNING] Tamaño de Disco debe ser mayor que 0\n");
            config->disk_size = -1;
        }
    }

    while (config->block_size == -1) {
        printf("Tamaño de Bloques (KB): ");
        getline(&str, &size, stdin);
        config->block_size = atoi(str);
        if (config->block_size <= 0) {
            fprintf(stderr, "[WARNING] Tamaño de Bloque debe ser mayor que 0\n");
            config->block_size = -1;
        }
        if (config->block_size > config->disk_size * 1000) {
            fprintf(stderr, "[WARNING] Tamaño de Bloque no puede ser mayor que el Tamaño de Disco\n");
            config->block_size = -1;
        }
    }
    
    while (config->asignacion == -1) {
        printf("Tipo de Asignacion [0: Contiguo / 1: Indexado / 2: Enlazado]: ");
        getline(&str, &size, stdin);
        config->asignacion = atoi(str);
        if (config->asignacion < 0 || config->asignacion > 2) {
            fprintf(stderr, "[WARNING] Tipo de Asignacion invalida\n");
            config->asignacion = -1;
        }
    }

    if (DEBUG) {
        printf("!     disk_size = %d\n", config->disk_size);
        printf("!     block_size = %d\n", config->block_size);
        printf("!     asignacion = %d\n", config->asignacion);
    }
}

void inicializar_config(struct Config *config) {
    config->disk_size = -1;
    config->block_size = -1;
    config->asignacion = -1;
    config->min_file_size = 50;
    config->max_file_size = 300;
    config->start_delay = 30;
    config->seed = 314159;
}