#include "asignacion.h"

int LOG = 1; // Imprimir creacion y eliminacion de archivos + stats
int DEBUG = 0;

struct Stats {
    int creados;
    int eliminados;
    int accesos;
    long long suma_accesos;
};

static const char *nombre_asignacion[] = {"Contiguo", "Enlazado", "Indexado"};

static long long time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static void sleepy(long long t) {
    long long falta = t - time_ms();
    if (falta <= 0) return;

    struct timespec ts;
    ts.tv_sec = falta / 1000;
    ts.tv_nsec = (falta % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

static void print_estado(const struct Config *config, const struct Disco *disco) {
    print_resumen_disco(disco);
    if (config->asignacion == CONTIGUO) print_fragmentacion(disco);
    print_mapa(disco);
}

// 1 si no se pudo crear el archivo
static int evento_crear(const struct Config *config, struct Disco *disco, struct Tabla *tabla, struct Stats *stats, long long tiempo) {
    int tamano = config->min_file_size + rand() % (config->max_file_size - config->min_file_size + 1);
    int resultado = crear_archivo(disco, tabla, config->asignacion, tamano);
    double seg = tiempo / 1000.0;

    if (resultado != CREAR_OK) {
        printf("\nX [%.2f s] No se pudo crear un archivo de %d KB: ", seg, tamano);
        if (resultado == CREAR_SIN_ESPACIO) printf("no hay bloques libres suficientes\n");
        else printf("hay bloques libres suficientes, pero no seguidos (fragmentacion externa)\n");
        return 1;
    }

    stats->creados++;
    if (LOG) {
        printf("\n+ [%.2f s] Creado -> ", seg);
        print_archivo(disco, &tabla->archivos[tabla->total - 1], config->asignacion);
        print_estado(config, disco);
    }
    return 0;
}

static void evento_eliminar(const struct Config *config, struct Disco *disco, struct Tabla *tabla, struct Stats *stats, long long tiempo) {
    double seg = tiempo / 1000.0;
    
    if (tabla->total == 0) {
        if (LOG) printf("[%.2f s] Sin archivos para eliminar\n", seg);
        return;
    }

    int idx = rand() % tabla->total;
    if (LOG) {
        printf("\n- [%.2f s] Eliminado -> ", seg);
        print_archivo(disco, &tabla->archivos[idx], config->asignacion);
    }

    eliminar_archivo(disco, tabla, config->asignacion, idx);
    stats->eliminados++;
    if (LOG) print_estado(config, disco);
}

static void evento_acceder(const struct Config *config, const struct Disco *disco, const struct Tabla *tabla, struct Stats *stats, long long tiempo) {
    double seg = tiempo / 1000.0;

    if (tabla->total == 0) {
        if (LOG) printf("[%.2f s] Sin archivos para acceder\n", seg);
        return;
    }

    const struct Archivo *a = &tabla->archivos[rand() % tabla->total];
    int posicion = rand() % (a->tamano * 1024);

    int logico, fisico;
    int accesos = acceder_archivo(disco, a, config->asignacion, posicion, &logico, &fisico);
    stats->accesos++;
    stats->suma_accesos += accesos;

    if (LOG) {
        printf("\nO [%.2f s] Acceso -> Archivo %d (%d KB), posicion %d B: bloque logico %d -> bloque fisico %d (%d accesos)\n",
               seg, a->id, a->tamano, posicion, logico, fisico, accesos);
    }
}

static void print_stats(const struct Config *config, const struct Disco *disco, const struct Tabla *tabla, const struct Stats *stats) {
    long long overhead, interna;
    calcular_espacio(disco, tabla, config->asignacion, &overhead, &interna);
    int ocupados = disco->total_bloques - disco->libres;

    printf("\n===== ESTADISTICAS (asignacion %s) =====\n", nombre_asignacion[config->asignacion]);
    printf("Utilizacion del disco: %d de %d bloques (%.1f%%)\n", ocupados, disco->total_bloques, 100.0 * ocupados / disco->total_bloques);
    printf("  - Bitmap: %d bloques\n", disco->bloques_bitmap);
    printf("  - Punteros / bloques indice: %.1f KB\n", overhead / (double)1024);
    printf("Fragmentacion interna: %.1f KB\n", interna / (double)1024);
    if (config->asignacion == CONTIGUO) print_fragmentacion(disco);
    printf("Archivos: %d creados, %d eliminados, %d en el disco\n", stats->creados, stats->eliminados, tabla->total);

    if (stats->accesos > 0) {
        printf("Accesos realizados: %d, promedio de accesos por localizacion: %.2f\n", stats->accesos, (double)stats->suma_accesos / stats->accesos);
    } else {
        printf("Accesos realizados: 0\n");
    }
}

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

    srand((unsigned int)config.seed);

    struct Disco disco;
    inicializar_disco(&disco, &config);
    struct Tabla tabla;
    inicializar_tabla(&tabla);
    struct Stats stats = {0, 0, 0, 0};

    if (LOG) {
        print_resumen_disco(&disco);
        print_mapa(&disco);
    }

    long long inicio = time_ms();
    long long prox_crear = inicio + config.create_delay;
    long long prox_eliminar = inicio + config.start_delay;
    long long prox_acceso = inicio + config.start_delay;
    int terminar = 0;

    while (!terminar) {
        long long proximo = prox_crear;
        if (prox_eliminar < proximo) proximo = prox_eliminar;
        if (prox_acceso < proximo) proximo = prox_acceso;
        sleepy(proximo);
        long long t = time_ms();

        if (t >= prox_crear) {
            terminar = evento_crear(&config, &disco, &tabla, &stats, prox_crear - inicio);
            prox_crear += config.create_delay;
        }
        if (!terminar && t >= prox_eliminar) {
            evento_eliminar(&config, &disco, &tabla, &stats, prox_eliminar - inicio);
            prox_eliminar += config.delete_delay;
        }
        if (!terminar && t >= prox_acceso) {
            evento_acceder(&config, &disco, &tabla, &stats, prox_acceso - inicio);
            prox_acceso += config.access_delay;
        }
    }

    print_mapa(&disco);
    print_stats(&config, &disco, &tabla, &stats);

    free_tabla(&tabla);
    free_disco(&disco);
    exit(EX_OK);
}
