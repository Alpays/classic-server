CC = gcc
CFLAGS = -Wall -O2

all: classic_server

classic_server: net_wrapper.c net_wrapper.h protocol.c protocol.h server.c
	$(CC) $(CFLAGS) -o classic_server protocol.c net_wrapper.c server.c 

clean:
	rm -f classic_server