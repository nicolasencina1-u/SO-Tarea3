almacenamiento: almacenamiento.c disco.c configuracion.c asignacion.c disco.h configuracion.h asignacion.h
	gcc -Wall -Wextra -std=c17 -lpthread almacenamiento.c disco.c configuracion.c asignacion.c -o almacenamiento

clean:
	rm -f almacenamiento

.PHONY: clean