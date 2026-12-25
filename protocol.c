/*

File: protocol.c

Description: Helper functions for Protocol 7 (c0.30)

*/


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
