#include "asignacion.h"

void inicializar_tabla(struct Tabla *t) {
    t->capacidad = 16;
    t->total = 0;
    t->siguiente_id = 1;
    t->archivos = malloc(t->capacidad * sizeof(struct Archivo));
    if (!t->archivos) {
        perror("Fallo al realizar 'malloc' en archivos");
        exit(EX_OSERR);
    }
}

void free_tabla(struct Tabla *t) {
    if (t == NULL) return;

    for (int i = 0; i < t->total; i++) {
        free(t->archivos[i].indices);
        free(t->archivos[i].datos);
    }
    free(t->archivos);
    t->archivos = NULL;
    t->total = 0;
    t->capacidad = 0;
}

static void agregar_a_tabla(struct Tabla *t, const struct Archivo *a) {
    if (t->total >= t->capacidad) {
        t->capacidad *= 2;
        struct Archivo *temp = realloc(t->archivos, t->capacidad * sizeof(struct Archivo));
        if (!temp) {
            perror("Fallo al realizar 'realloc' en archivos");
            exit(EX_OSERR);
        }
        t->archivos = temp;
    }
    t->archivos[t->total++] = *a;
}

// Calcular cant bloques para tamano X
static int bloques_necesarios(int tamano, int bytes) {
    return (tamano * 1024 - 1) / bytes + 1;
}

static int *crear_arreglo(int cantidad) {
    int *p = malloc(cantidad * sizeof(int));
    if (!p) {
        perror("Fallo al realizar 'malloc' en arreglo de bloques");
        exit(EX_OSERR);
    }
    return p;
}

static void reservar_libres(struct Disco *d, int cantidad, int *destino) {
    int b = 0;
    for (int i = 0; i < cantidad; i++) {
        b = buscar_libre(d, b);
        reservar_bloque(d, b);
        destino[i] = b;
    }
}

// Imprimir los primeros MAX_BLOQUES_LISTA bloques de una lista
static void print_lista(const int *bloques, int cantidad) {
    printf("[");
    for (int i = 0; i < cantidad && i < MAX_BLOQUES_LISTA; i++) {
        printf("%s%d", i > 0 ? ", " : "", bloques[i]);
    }
    if (cantidad > MAX_BLOQUES_LISTA) printf(", ... (%d en total)", cantidad);
    printf("]");
}

// CONTIGUO

static int crear_contiguo(struct Disco *d, struct Archivo *a) {
    a->num_bloques = bloques_necesarios(a->tamano, d->tam_bloque);
    if (a->num_bloques > d->libres) return CREAR_SIN_ESPACIO;

    int inicio = buscar_hueco(d, a->num_bloques);
    if (inicio == -1) return CREAR_FRAGMENTADO;

    for (int b = inicio; b < inicio + a->num_bloques; b++) {
        reservar_bloque(d, b);
    }
    a->inicio = inicio;
    a->fin = inicio + a->num_bloques - 1;
    return CREAR_OK;
}

static void liberar_contiguo(struct Disco *d, const struct Archivo *a) {
    for (int b = a->inicio; b <= a->fin; b++) {
        liberar_bloque(d, b);
    }
}

// ENLAZADO

static int crear_enlazado(struct Disco *d, struct Archivo *a) {
    a->num_bloques = bloques_necesarios(a->tamano, d->tam_bloque - TAM_PUNTERO);
    if (a->num_bloques > d->libres) return CREAR_SIN_ESPACIO;

    int anterior = -1;
    int b = 0;
    for (int i = 0; i < a->num_bloques; i++) {
        b = buscar_libre(d, b);
        reservar_bloque(d, b);
        if (anterior == -1) a->primero = b;
        else d->siguiente[anterior] = b;
        anterior = b;
    }
    return CREAR_OK;
}

static void liberar_enlazado(struct Disco *d, const struct Archivo *a) {
    int b = a->primero;
    while (b != -1) {
        int sig = d->siguiente[b];
        d->siguiente[b] = -1;
        liberar_bloque(d, b);
        b = sig;
    }
}

// INDEXADO

static int crear_indexado(struct Disco *d, struct Archivo *a) {
    int punteros = d->tam_bloque / TAM_PUNTERO;
    a->num_bloques = bloques_necesarios(a->tamano, d->tam_bloque);

    int bloques_indice;
    if (a->num_bloques <= punteros) {
        a->nivel = 1;
        a->num_indices = 0;
        bloques_indice = 1;
    } else {
        a->nivel = 2;
        a->num_indices = (a->num_bloques - 1) / punteros + 1;
        bloques_indice = 1 + a->num_indices;
    }

    if (a->num_bloques + bloques_indice > d->libres) return CREAR_SIN_ESPACIO;

    reservar_libres(d, 1, &a->bloque_raiz);
    if (a->nivel == 2) {
        a->indices = crear_arreglo(a->num_indices);
        reservar_libres(d, a->num_indices, a->indices);
    }
    a->datos = crear_arreglo(a->num_bloques);
    reservar_libres(d, a->num_bloques, a->datos);
    return CREAR_OK;
}

static void liberar_indexado(struct Disco *d, struct Archivo *a) {
    liberar_bloque(d, a->bloque_raiz);
    for (int i = 0; i < a->num_indices; i++) {
        liberar_bloque(d, a->indices[i]);
    }
    for (int i = 0; i < a->num_bloques; i++) {
        liberar_bloque(d, a->datos[i]);
    }
    free(a->indices);
    a->indices = NULL;
    free(a->datos);
    a->datos = NULL;
}

// GENERAL

int crear_archivo(struct Disco *d, struct Tabla *t, int asignacion, int tamano) {
    struct Archivo nuevo;
    memset(&nuevo, 0, sizeof(struct Archivo));
    nuevo.tamano = tamano;

    int resultado;
    switch (asignacion) {
        case CONTIGUO:
            resultado = crear_contiguo(d, &nuevo);
            break;
        case ENLAZADO:
            resultado = crear_enlazado(d, &nuevo);
            break;
        case INDEXADO:
            resultado = crear_indexado(d, &nuevo);
            break;
        default:
            fprintf(stderr, "Asignacion %d invalida\n", asignacion);
            exit(EX_SOFTWARE);
    }

    if (resultado != CREAR_OK) return resultado;

    nuevo.id = t->siguiente_id++;
    agregar_a_tabla(t, &nuevo);
    return CREAR_OK;
}

void eliminar_archivo(struct Disco *d, struct Tabla *t, int asignacion, int idx) {
    struct Archivo *a = &t->archivos[idx];

    switch (asignacion) {
        case CONTIGUO:
            liberar_contiguo(d, a);
            break;
        case ENLAZADO:
            liberar_enlazado(d, a);
            break;
        case INDEXADO:
            liberar_indexado(d, a);
            break;
        default:
            fprintf(stderr, "Asignacion %d invalida\n", asignacion);
            exit(EX_SOFTWARE);
    }

    t->archivos[idx] = t->archivos[t->total - 1];
    t->total--;
}

int acceder_archivo(const struct Disco *d, const struct Archivo *a, int asignacion, int posicion, int *logico, int *fisico) {
    switch (asignacion) {
        case CONTIGUO:
            *logico = posicion / d->tam_bloque;
            *fisico = a->inicio + *logico;
            return 1;
        case ENLAZADO: {
            *logico = posicion / (d->tam_bloque - TAM_PUNTERO);
            int b = a->primero;
            int accesos = 1;
            for (int i = 0; i < *logico; i++) {
                b = d->siguiente[b];
                accesos++;
            }
            *fisico = b;
            return accesos;
        }
        case INDEXADO:
            *logico = posicion / d->tam_bloque;
            *fisico = a->datos[*logico];
            return a->nivel + 1;
        default:
            fprintf(stderr, "Asignacion %d invalida\n", asignacion);
            exit(EX_SOFTWARE);
    }
}

// Bytes de punteros/indices y frag interna
void calcular_espacio(const struct Disco *d, const struct Tabla *t, int asignacion, long long *overhead, long long *interna) {
    *overhead = 0;
    *interna = 0;

    for (int i = 0; i < t->total; i++) {
        const struct Archivo *a = &t->archivos[i];
        long long utiles = d->tam_bloque;

        if (asignacion == ENLAZADO) {
            utiles -= TAM_PUNTERO;
            *overhead += (long long)a->num_bloques * TAM_PUNTERO;
        } else if (asignacion == INDEXADO) {
            *overhead += (long long)(1 + a->num_indices) * d->tam_bloque;
        }

        *interna += a->num_bloques * utiles - (long long)a->tamano * 1024;
    }
}

void print_archivo(const struct Disco *d, const struct Archivo *a, int asignacion) {
    printf("Archivo %d: %d KB, %d bloques de datos, ", a->id, a->tamano, a->num_bloques);

    switch (asignacion) {
        case CONTIGUO:
            printf("bloques [%d - %d]\n", a->inicio, a->fin);
            break;
        case ENLAZADO: {
            int b = a->primero;
            printf("cadena: ");
            for (int i = 0; i < a->num_bloques && i < MAX_BLOQUES_LISTA; i++) {
                printf("%d -> ", b);
                b = d->siguiente[b];
            }
            if (a->num_bloques > MAX_BLOQUES_LISTA) printf("... -> ");
            printf("fin\n");
            break;
        }
        case INDEXADO:
            printf("indice de %d nivel(es), raiz en bloque %d", a->nivel, a->bloque_raiz);
            if (a->nivel == 2) {
                printf(", bloques indice: ");
                print_lista(a->indices, a->num_indices);
            }
            printf(", datos: ");
            print_lista(a->datos, a->num_bloques);
            printf("\n");
            break;
    }
}

void print_tabla(const struct Disco *d, const struct Tabla *t, int asignacion) {
    printf("Archivos en el disco: %d\n", t->total);
    for (int i = 0; i < t->total; i++) {
        printf("  ");
        print_archivo(d, &t->archivos[i], asignacion);
    }
}