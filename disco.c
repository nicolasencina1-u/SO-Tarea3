#include "disco.h"

struct Bitmap *crear_bitmap(int bloques) {
    struct Bitmap *bm = malloc(sizeof(struct Bitmap));
    if (!bm) { return NULL; }
    bm->bloques = bloques;
    bm->bits = calloc((bloques + 7)/8, 1);
    if (!bm->bits) {
        free(bm);
        return NULL;
    }
    return bm;
}

void free_bitmap(struct Bitmap *bm) {
    if (bm == NULL) return;
    free(bm->bits);
    free(bm);
}

int get(struct Bitmap *bm, int i) {
    return (bm->bits[i / 8] >> (i % 8)) & 1;
}

void set(struct Bitmap *bm, int i) {
    bm->bits[i / 8] |= (1 << (i % 8));
}

void clear(struct Bitmap *bm, int i) {
    bm->bits[i / 8] &= ~(1 << (i % 8));
}

int calcular_total_bloques(int disk_size, int block_size) {
    return disk_size * 1024 / block_size;
}

// Bloques para guardar el bitmap
int calcular_bloques_bitmap(int total_bloques, int block_size) {
    int bytes_bitmap = (total_bloques + 7) / 8;
    int tam_bloque = block_size * 1024;
    return (bytes_bitmap + tam_bloque - 1) / tam_bloque;
}

void inicializar_disco(struct Disco *d, const struct Config *config) {
    d->tam_bloque = config->block_size * 1024;
    d->total_bloques = calcular_total_bloques(config->disk_size, config->block_size);
    d->bloques_bitmap = calcular_bloques_bitmap(d->total_bloques, config->block_size);
    d->libres = d->total_bloques;

    d->bitmap = crear_bitmap(d->total_bloques);
    if (!d->bitmap) {
        perror("Fallo al crear el bitmap");
        exit(EX_OSERR);
    }

    for (int i = 0; i < d->bloques_bitmap; i++) {
        reservar_bloque(d, i);
    }

    d->siguiente = NULL;
    if (config->asignacion == ENLAZADO) {
        d->siguiente = malloc(d->total_bloques * sizeof(int));
        if (!d->siguiente) {
            perror("Fallo al realizar 'malloc' en siguiente");
            exit(EX_OSERR);
        }
        for (int i = 0; i < d->total_bloques; i++) {
            d->siguiente[i] = -1;
        }
    }
}

void free_disco(struct Disco *d) {
    if (d == NULL) return;

    free_bitmap(d->bitmap);
    d->bitmap = NULL;

    free(d->siguiente);
    d->siguiente = NULL;

    d->total_bloques = 0;
    d->libres = 0;
}

void reservar_bloque(struct Disco *d, int i) {
    set(d->bitmap, i);
    d->libres--;
}

void liberar_bloque(struct Disco *d, int i) {
    clear(d->bitmap, i);
    d->libres++;
}

// Primer bloque libre desde la posicion 'desde' (-1 si no hay)
int buscar_libre(const struct Disco *d, int desde) {
    for (int i = desde; i < d->total_bloques; i++) {
        if (!get(d->bitmap, i)) return i;
    }
    return -1;
}

// First-fit
int buscar_hueco(const struct Disco *d, int cantidad) {
    int largo = 0;
    for (int i = 0; i < d->total_bloques; i++) {
        if (get(d->bitmap, i)) {
            largo = 0;
        } else {
            largo++;
            if (largo == cantidad) return i - cantidad + 1;
        }
    }
    return -1;
}

// Grupos de bloques libres seguidos y tamaño del mayor
void contar_huecos(const struct Disco *d, int *cantidad, int *mayor) {
    int largo = 0;
    *cantidad = 0;
    *mayor = 0;

    for (int i = 0; i < d->total_bloques; i++) {
        if (get(d->bitmap, i)) {
            largo = 0;
        } else {
            if (largo == 0) (*cantidad)++;
            largo++;
            if (largo > *mayor) *mayor = largo;
        }
    }
}

double fragmentacion_externa(const struct Disco *d) {
    if (d->libres == 0) return 0.0;

    int cantidad, mayor;
    contar_huecos(d, &cantidad, &mayor);
    return 100.0 * (1.0 - (double)mayor / d->libres);
}

void print_resumen_disco(const struct Disco *d) {
    int ocupados = d->total_bloques - d->libres;
    printf("Disco: %d bloques de %d bytes | ocupados: %d (%.1f%%, %d del bitmap) | libres: %d\n",
           d->total_bloques, d->tam_bloque, ocupados, 100.0 * ocupados / d->total_bloques,
           d->bloques_bitmap, d->libres);
}

void print_fragmentacion(const struct Disco *d) {
    int cantidad, mayor;
    contar_huecos(d, &cantidad, &mayor);
    printf("Fragmentacion externa: %.1f%% (%d huecos, hueco mayor: %d bloques)\n",
           fragmentacion_externa(d), cantidad, mayor);
}

void print_mapa(const struct Disco *d) {
    if (d->total_bloques > MAX_BLOQUES_MAPA) return;

    printf("Mapa (M: bitmap, #: ocupado, .: libre):\n");
    for (int i = 0; i < d->total_bloques; i++) {
        if (i % 32 == 0) printf("%4d | ", i);

        char c = '.';
        if (i < d->bloques_bitmap) c = 'M';
        else if (get(d->bitmap, i)) c = '#';
        printf("%c", c);

        if ((i + 1) % 8 == 0) printf(" ");
        if ((i + 1) % 32 == 0 || i == d->total_bloques - 1) printf("\n");
    }
}