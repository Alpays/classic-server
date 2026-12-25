CC = gcc
CFLAGS = -Wall -O2 -g -fsanitize=address,undefined

all: classic_server

classic_server: net_wrapper.c net_wrapper.h protocol.c protocol.h server.c server.h main.c console.h console.c
	$(CC) $(CFLAGS) -o classic_server console.c protocol.c net_wrapper.c server.c main.c

clean:
	rm -f classic_server