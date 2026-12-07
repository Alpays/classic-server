#include "protocol.h"

int getPacketSize(int packet)
{
    switch (packet)
    {
    case MC_IDENTIFY:
        return 131;
        break;
    case MC_LEVELINIT:
        return 1;
        break;
    case MC_DISCONNECT:
        return 65;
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
