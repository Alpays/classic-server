#pragma once

#include "net_wrapper.h"

#define C2S_IDENTIFY 0x00
#define C2S_SET_BLOCK 0x05
#define C2S_POSITION 0x08
#define C2S_MESSAGE 0x0D 

#define MC_MAXPLAYERS 16
#define MC_MAXPACKET 1024 + 131

int getPacketSize(int packet);
int isValidPacket(int packet);

typedef struct 
{
    socket_t socket;
    char buff[MC_MAXPACKET];
    int used;
    struct sockaddr_in netInfo;
} Client;

