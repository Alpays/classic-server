CC = gcc
CFLAGS = -Wall -O2 -g -fsanitize=address,undefined

all: classic_server

classic_server: compability_layer.c compability_layer.h protocol.c protocol.h server.c server.h main.c console.h console.c world.h world.c
	$(CC) $(CFLAGS) -o classic_server console.c protocol.c compability_layer.c server.c world.c main.c

clean:
	rm -f classic_server