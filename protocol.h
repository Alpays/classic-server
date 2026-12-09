#pragma once

#include "net_wrapper.h"

#define C2S_IDENTIFY   0x00 // Shared
#define C2S_SET_BLOCK  0x05
#define C2S_POSITION   0x08
#define C2S_MESSAGE    0x0d

#define S2C_IDENTIFY   0x00
#define S2C_LEVEL_INIT 0x02
#define S2C_DISCONNECT 0x0e

#define MC_MAXPLAYERS 16
#define MC_MAXPACKET 1024 + 131

int getPacketSize(int packet);
int isValidPacket(int packet);

void write_string(uint8_t* packet, const char* string);
int tcp_send(socket_t socket, uint8_t* packet, size_t size);

typedef struct 
{
    socket_t socket;
    uint8_t buff[MC_MAXPACKET];
    int used;
    struct sockaddr_in netInfo;
    uint8_t username[16];
} Client;

