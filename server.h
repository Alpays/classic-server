/*

File: server.h

Description: Methods for TCP Server and some other server stuff such as world/properties files.

*/


#pragma once

#define def_serverName "Custom 0.30c Minecraft Server (C)"
#define def_serverMotd "A Minecraft Server"
#define def_port 25565

#include <ctype.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

typedef struct 
{
    char name[64];
    char motd[64];
    int port;
    uint8_t playerCount;
} Server;

extern Server server;

/* Packet Handling */

void sendPacket(int id, int packetType, ...);
int handlePacket(int id, uint8_t* packet, size_t size);
int onPacketReceived(int id, uint8_t* packet, size_t size);
int tcp_send(socket_t socket, uint8_t* packet, size_t size);

/* Other server stuff */
void drop_client(int i);
void readServerConfig(Server* s);


/* Utility */
void write_string(uint8_t* packet, const char* string);

#ifdef __linux__
char* strlwr(char *s);
#endif 