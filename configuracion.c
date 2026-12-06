#include "configuracion.h"
#include "disco.h"

void inicializar_config(struct Config *config) {
    config->disk_size = -1;
    config->block_size = -1;
    config->asignacion = -1;
    config->min_file_size = -1;
    config->max_file_size = -1;
    config->start_delay = 30000;
    config->create_delay = 2000;
    config->delete_delay = 5000;
    config->access_delay = 5000;
    config->seed = 314159;
}

static char *trim(char *s) {
    while (isspace((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[len - 1] = '\0';
        len--;
    }
    return s;
}

static int convertir_entero(const char *texto, long *val) {
    char *fin = NULL;
    errno = 0;
    long v = strtol(texto, &fin, 10);
    if (fin == texto || *fin != '\0' || errno == ERANGE) return 0;
    *val = v;
    return 1;
}

static int en_rango(const char *nombre, long val, long min, long max, const char *prefijo) {
    if (val < min || val > max) {
        fprintf(stderr, "%s'%s' debe ser un entero entre %ld y %ld\n", prefijo, nombre, min, max);
        return 0;
    }
    return 1;
}

static int validar_config(const struct Config *c, const char *prefijo) {
    // El disco debe tener al menos 1 bloque de datos ademas del bitmap
    if (c->disk_size != -1 && c->block_size != -1) {
        int total = calcular_total_bloques(c->disk_size, c->block_size);
        int bitmap = calcular_bloques_bitmap(total, c->block_size);
        if (total < bitmap + 1) {
            fprintf(stderr, "%s'block_size' es demasiado grande para 'disk_size' (el disco tendria %d bloques, de los cuales %d serian del bitmap; se necesita al menos 1 de datos)\n", prefijo, total, bitmap);
            return 0;
        }
    }

    // Rango de tamanos de archivo
    if (c->min_file_size != -1 && c->max_file_size != -1 && c->max_file_size < c->min_file_size) {
        fprintf(stderr, "%s'max_file_size' debe ser mayor o igual a 'min_file_size'\n", prefijo);
        return 0;
    }

    // Validacion bloques punteros indexado
    if (c->asignacion == INDEXADO && c->block_size != -1 && c->max_file_size != -1) {
        long long punteros = (long long)c->block_size * 1024 / TAM_PUNTERO;
        long long bloques_max = (c->max_file_size + c->block_size - 1) / c->block_size;
        if (bloques_max > punteros * punteros) {
            fprintf(stderr, "%s'max_file_size' no cabe en un indice de 2 niveles (maximo %lld KB con bloques de %d KB)\n",
                    prefijo, punteros * punteros * c->block_size, c->block_size);
            return 0;
        }
    }

    return 1;
}

// Validar param
static long param_archivo(const char *param, const char *val, long min, long max) {
    long v;
    if (!convertir_entero(val, &v)) {
        fprintf(stderr, "Archivo de configuracion: '%s' debe ser un entero (valor recibido: '%s')\n", param, val);
        exit(EX_USAGE);
    }
    if (!en_rango(param, v, min, max, "Archivo de configuracion: ")) exit(EX_USAGE);
    return v;
}

static void leer_archivo_config(const char *archivo, struct Config *config) {
    FILE *f = fopen(archivo, "r");
    if (f == NULL) {
        perror("Error al leer el archivo de configuracion");
        exit(EX_USAGE);
    }
    if (DEBUG) { printf("!   Archivo %s: abierto\n", archivo); }

    char *str = NULL;
    size_t size = 0;

    while (getline(&str, &size, f) != -1) {
        char *resto = str;
        char *param = trim(strsep(&resto, "="));

        // Ignorar lineas en blanco
        if (resto == NULL) {
            if (*param != '\0') {
                fprintf(stderr, "[WARNING] Linea de configuracion invalida: '%s'\n", param);
            }
            continue;
        }

        char *val = trim(resto);
        if (DEBUG) { printf("!   %s = %s\n", param, val); }
        
        
        if (strcmp(param, "disk_size") == 0) {
            config->disk_size = (int)param_archivo(param, val, 1, LIMITE_KB);
        } else if (strcmp(param, "block_size") == 0) {
            config->block_size = (int)param_archivo(param, val, 1, LIMITE_KB);
        } else if (strcmp(param, "asignacion") == 0) {
            config->asignacion = (int)param_archivo(param, val, 0, 2);
        } else if (strcmp(param, "min_file_size") == 0) {
            config->min_file_size = (int)param_archivo(param, val, 1, LIMITE_KB);
        } else if (strcmp(param, "max_file_size") == 0) {
            config->max_file_size = (int)param_archivo(param, val, 1, LIMITE_KB);
        } else if (strcmp(param, "start_delay") == 0) {
            config->start_delay = (int)param_archivo(param, val, 0, INT_MAX);
        } else if (strcmp(param, "create_delay") == 0) {
            config->create_delay = (int)param_archivo(param, val, 1, INT_MAX);
        } else if (strcmp(param, "delete_delay") == 0) {
            config->delete_delay = (int)param_archivo(param, val, 1, INT_MAX);
        } else if (strcmp(param, "access_delay") == 0) {
            config->access_delay = (int)param_archivo(param, val, 1, INT_MAX);
        } else if (strcmp(param, "seed") == 0) {
            config->seed = (int)(param_archivo(param, val, 0, LONG_MAX) % INT_MAX);
        } else if (strcmp(param, "debug") == 0) {
            DEBUG = (int)param_archivo(param, val, 0, 1);
        } else {
            fprintf(stderr, "[WARNING] Parametro de configuracion '%s' inexistente con valor '%s'\n", param, val);
        }
    }

    free(str);
    fclose(f);

    if (!validar_config(config, "Archivo de configuracion: ")) exit(EX_USAGE);
}

static int leer_terminal(const char *param, const char *nombre, long min, long max) {
    char *str = NULL;
    size_t size = 0;
    long val;

    while (1) {
        printf("%s", param);
        fflush(stdout);

        // Anti CTRL+D
        if (getline(&str, &size, stdin) == -1) {
            free(str);
            exit(EX_NOINPUT);
        }

        if (!convertir_entero(trim(str), &val)) {
            fprintf(stderr, "[WARNING] '%s' debe ser un entero\n", nombre);
            continue;
        }
        if (!en_rango(nombre, val, min, max, "[WARNING] ")) continue;

        free(str);
        return (int)val;
    }
}

void read_config(char *archivo, struct Config *config) {
    if (strcmp(archivo, "") != 0) {
        leer_archivo_config(archivo, config);
    }

    while (config->disk_size == -1) {
        config->disk_size = leer_terminal("Tamaño de Disco (MB): ", "disk_size", 1, LIMITE_KB);
        if (!validar_config(config, "[WARNING] ")) config->disk_size = -1;
    }

    while (config->block_size == -1) {
        config->block_size = leer_terminal("Tamaño de Bloques (KB): ", "block_size", 1, LIMITE_KB);
        if (!validar_config(config, "[WARNING] ")) config->block_size = -1;
    }

    while (config->asignacion == -1) {
        config->asignacion = leer_terminal("Tipo de Asignacion [0: Contiguo / 1: Enlazado / 2: Indexado]: ", "asignacion", 0, 2);
        if (!validar_config(config, "[WARNING] ")) config->asignacion = -1;
    }

    while (config->min_file_size == -1) {
        config->min_file_size = leer_terminal("Tamaño minimo de archivo (KB): ", "min_file_size", 1, LIMITE_KB);
        if (!validar_config(config, "[WARNING] ")) config->min_file_size = -1;
    }

    while (config->max_file_size == -1) {
        config->max_file_size = leer_terminal("Tamaño maximo de archivo (KB): ", "max_file_size", 1, LIMITE_KB);
        if (!validar_config(config, "[WARNING] ")) config->max_file_size = -1;
    }

    if (DEBUG) {
        printf("!   disk_size = %d\n", config->disk_size);
        printf("!   block_size = %d\n", config->block_size);
        printf("!   asignacion = %d\n", config->asignacion);
        printf("!   min_file_size = %d\n", config->min_file_size);
        printf("!   max_file_size = %d\n", config->max_file_size);
    }
}