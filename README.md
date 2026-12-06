# Simulador de Asignación de Archivos en Disco

Simulador en C de un disco dividido en bloques con tres mecanismos de asignación: **contigua**, **enlazada** e **indexada**. Crea archivos de tamaño aleatorio cada cierto tiempo y pasado una pausa inicial elimina archivos y simula accesos a posiciones lógicas. Registra la fragmentación y muestra estadísticas cuando ya no se puede crear un archivo.

---

## Compilación

Con el `Makefile`:

```
make
make clean
```

O directamente con `gcc` (no se usan hilos pero `-lpthread` está como compilación estricta en la rúbrica de la tarea):

```
gcc -Wall -Wextra -std=c17 -lpthread almacenamiento.c disco.c configuracion.c asignacion.c -o almacenamiento
```

## Ejecución

```
./almacenamiento [config.txt]
```

- Sin argumentos, el programa pregunta por terminal el tamaño del disco, el tamaño de bloque, el tipo de asignación y el rango de tamaños de archivo. Los tiempos usan sus valores por defecto.
- Con un archivo de configuración, lee los parámetros del archivo y solo pregunta por terminal los que falten.

### Parámetros

| Parámetro | Unidad | Por defecto | Valores válidos |
|---|---|---|---|
| `disk_size` | MB | se pregunta | 1 a 2097151 |
| `block_size` | KB | se pregunta | 1 a 2097151. El disco debe quedar con al menos 1 bloque de datos además del bitmap |
| `asignacion` | – | se pregunta | `0` contigua, `1` indexada, `2` enlazada |
| `min_file_size` | KB | se pregunta | 1 o más |
| `max_file_size` | KB | se pregunta | mayor o igual a `min_file_size`. En indexada debe caber en un índice de 2 niveles |
| `start_delay` | ms | 30000 | 0 o más. Tiempo antes del primer evento de eliminar y de acceder |
| `create_delay` | ms | 2000 | 1 o más |
| `delete_delay` | ms | 5000 | 1 o más |
| `access_delay` | ms | 5000 | 1 o más |
| `seed` | – | 314159 | entero de 0 o más, de cualquier largo |
| `debug` | – | 0 | `0` o `1`. Imprime cada parámetro que se lee |

Formato del archivo: una línea `parametro=valor`. Una línea sin `=` o un parámetro desconocido genera un `[WARNING]`. Un valor que no es entero o está fuera de rango termina el programa con un mensaje.

Los límites de 2097151 (`INT_MAX / 1024`) existen para que `valor * 1024` no desborde un `int`.

### Funciones

1. Lee y valida la configuración, crea el disco y la tabla de archivos.
2. Cada `create_delay` ms crea un archivo con tamaño aleatorio entre `min_file_size` y `max_file_size`.
3. Desde `start_delay` ms, cada `delete_delay` ms elimina un archivo aleatorio, y cada `access_delay` ms accede a una posición aleatoria de un archivo aleatorio.
4. Si una creación de archivo falla (no hay bloques libres suficientes, o en contigua hay bloques libres pero no seguidos), termina e imprime las estadísticas.

### Salida

Cada evento se imprime con su instante (en segundos desde el inicio), el archivo afectado con sus bloques y el estado del disco. Si el disco tiene 128 bloques o menos, se dibuja el mapa de bloques (`M` bitmap, `#` ocupado, `.` libre).

Al final se imprime utilización del disco (con los bloques del bitmap y los KB de punteros o bloques índice), fragmentación interna, fragmentación externa (solo en contigua), archivos creados, eliminados y presentes, y el promedio de accesos por localización.

---

## Decisiones de Diseño

- **Módulos de trabajo**: `almacenamiento.c` tiene el `main` y el bucle de eventos. `configuracion.c` lee y valida parámetros, `disco.c` maneja los bloques, y `asignacion.c` tiene la tabla de archivos y los tres mecanismos.

- **Bitmap**: 1 bit por bloque (libre u ocupado). El bitmap ocupa los primeros bloques del disco, que quedan marcados como ocupados y cuentan en la utilización de disco.

- **Datos de mecanismos**:
  - Contigua: se guarda `inicio` y `fin` en la entrada del archivo.
  - Enlazada: el archivo guarda `primero`. El puntero al siguiente bloque está en `disco->siguiente[]`, que "simula" el contenido de cada bloque y solo se reserva en enlazada. Dado que cada bloque "guarda" su puntero, los datos por bloque son `tam_bloque - 4`.
  - Indexada: el archivo guarda el contenido de sus bloques índice (`indices` y `datos`).

- **Puntero de 4 bytes** (`TAM_PUNTERO`): Se eligieron 4 bytes como un buen punto medio. Con 2 bytes se direccionan 65.536 bloques, y un disco de 100 MB con bloques de 1 KB ya tiene 102.400. 8 bytes exageraría el overhead (con bloques de 1 KB, un índice cabría solo 128 punteros).

- **Contigua con first-fit**: Usa el primer hueco que alcance. Enlazada e indexada toman siempre los primeros bloques libres en orden, así que con las eliminaciones los bloques quedan repartidos.

- **Indexación multinivel**: Si los bloques de datos caben en un bloque índice (`P = tam_bloque / 4` punteros), usa 1 nivel. Si no, usa 2: una raíz que apunta a bloques índice, y estos a los datos.

- **Costo de acceso** (cantidad de bloques leídos para llegar al bloque lógico `k`):

  | Mecanismo | Accesos |
  |---|---|
  | Contigua | 1 (se calcula `inicio + k`) |
  | Enlazada | `k + 1` (se sigue la cadena desde el primer bloque) |
  | Indexada con 1 nivel | 2 (bloque índice y dato) |
  | Indexada con 2 niveles | 3 (raíz, bloque índice y dato) |

La posición lógica es un byte aleatorio dentro del archivo.

- **Fragmentación externa**: `100 * (1 - hueco_mayor / bloques_libres)`. Se registra y se imprime solo en contigua, que es donde impide asignar archivos. En enlazada e indexada cualquier bloque libre sirve.

- **Fragmentación interna**: Bytes perdidos en el último bloque de cada archivo. En enlazada no se cuenta el puntero como pérdida, porque ya va en el overhead.

- **Tabla de archivos compacta**: Es un arreglo dinámico con un `id`. Al eliminar, el último archivo se mueve al lugar del eliminado.

- **Tiempo con "próximo evento"**: Cada evento tiene su próximo instante (`CLOCK_MONOTONIC`) y el programa duerme con `nanosleep` hasta el menor.

- **Fin de la simulación**: La única condición es que falle una creación.

- **Tabla vacía**: Si toca eliminar o acceder y no hay archivos, el evento se salta.

- **Listas de bloques recortadas**: al imprimir un archivo enlazado o indexado se muestran solo los primeros 16 bloques (`MAX_BLOQUES_LISTA`) y el total.

---

## Estructura del Código

### `configuracion.c` / `configuracion.h`
* `inicializar_config()`: Deja los parámetros pedidos en `-1` y los de tiempo y la semilla en sus valores por defecto.
* `read_config()`: Lee el archivo (si hay) y pregunta por terminal los parámetros que faltan.
* `leer_archivo_config()`: Parsea `parametro=valor` y valida cada uno.
* `leer_terminal()`: Pregunta hasta recibir un entero válido.
* `validar_config()`: Validaciones que cruzan parámetros (bloque vs disco, `max >= min`, capacidad del índice).
* `convertir_entero()` / `en_rango()`: Conversión con `strtol` que rechaza texto no numérico, y chequeo de rango.

### `disco.c` / `disco.h`
* `crear_bitmap()` / `free_bitmap()` / `get()` / `set()` / `clear()`: El bitmap.
* `calcular_total_bloques()` / `calcular_bloques_bitmap()`: Cálculos de bloques en el disco.
* `inicializar_disco()` / `free_disco()`: Crean el disco, reservan los bloques del bitmap y, en enlazada, el arreglo `siguiente[]`.
* `reservar_bloque()` / `liberar_bloque()`: Marcan un bloque y actualizan el contador de libres.
* `buscar_libre()` / `buscar_hueco()`: Primer bloque libre desde una posición, y primer hueco con `n` bloques seguidos (first-fit).
* `contar_huecos()` / `fragmentacion_externa()`: Cantidad de huecos, hueco mayor y porcentaje de fragmentación.
* `print_resumen_disco()` / `print_fragmentacion()` / `print_mapa()`: Salida del estado del disco.

### `asignacion.c` / `asignacion.h`
* `inicializar_tabla()` / `free_tabla()`: Tabla de archivos (libera también los arreglos de los archivos indexados).
* `crear_archivo()` / `eliminar_archivo()`: Eligen el mecanismo, registran el archivo y, al eliminar, rellenan el hueco con el último de la tabla.
* `crear_contiguo()` / `liberar_contiguo()`, `crear_enlazado()` / `liberar_enlazado()`, `crear_indexado()` / `liberar_indexado()`: Lógica de cada mecanismo.
* `acceder_archivo()`: Localiza una posición y devuelve bloque lógico, bloque físico y accesos.
* `calcular_espacio()`: Bytes de punteros o índices y bytes de fragmentación interna.
* `print_archivo()`: Ubicación de archivos.

### `almacenamiento.c`
* `main()`: Lee la configuración, crea el disco y la tabla, y corre el bucle de eventos.
* `evento_crear()` / `evento_eliminar()` / `evento_acceder()`: Cada evento.
* `print_stats()`: Estadísticas finales.
* `time_ms()` / `sleepy()` / `print_estado()`: Reloj, espera y salida de estado.

---

## Archivos de Prueba

Cada ejemplo termina solo y con retardos cortos:

* `config.txt`: disco de 128 bloques (se ve el mapa), contigua. Dura unos 20 s. Cambiando `asignacion=1` o `asignacion=2` se prueban los otros mecanismos con la misma semilla y la misma secuencia de archivos, lo que permite compararlos.
* `config_frag.txt`: contigua. Dura unos 10 s y termina porque hay bloques libres pero no seguidos.
* `config_index.txt`: disco de 4 MB con bloques de 1 KB y archivos de 200 a 600 KB. Aparecen archivos indexados de 1 y de 2 niveles. Con `asignacion=1` se ve el costo de recorrer la cadena en enlazada.

## Limitaciones

- No se maneja `SIGINT`: Ctrl+C termina el programa sin imprimir estadísticas.
- Si las eliminaciones alcanzan a las creaciones (por ejemplo `delete_delay` mucho menor que `create_delay`), el disco nunca se llena y la simulación no termina.
- El mapa de bloques solo se dibuja con 128 bloques o menos.