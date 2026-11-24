almacenamiento: almacenamiento.c disco.c configuracion.c disco.h configuracion.h
	gcc -Wall -Wextra -std=c17 almacenamiento.c disco.c configuracion.c -o almacenamiento

clean:
	rm -f almacenamiento

.PHONY: clean