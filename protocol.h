#pragma once

#define MC_IDENTIFY 0x00
#define MC_LEVELINIT 0x02
#define MC_DISCONNECT 0x0e

int getPacketSize(int packet);
int isValidPacket(int packet);