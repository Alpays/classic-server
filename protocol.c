#include "protocol.h"

int getPacketSize(int packet)
{
    switch (packet)
    {
    case C2S_IDENTIFY:
        return 131;
        break;

    default:
        return -1;
        break;
    }
}

int isValidPacket(int packet)
{
    if(getPacketSize(packet != -1)) return 1;
    return 0;
}

void write_string(uint8_t* packet, const char* string)
{
    for(int i = 0; i < strlen(string); ++i)
    {
        packet[i] = string[i];
    }
}


int tcp_send(socket_t socket, uint8_t* packet, size_t size)
{
    int sent = 0;

    while(sent < size)
    {
        int n = send(socket, packet + sent, size - sent,0);
        if(n < 1) return n;
        sent+=n;
    }
    return 0;
}