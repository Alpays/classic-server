/*

File: protocol.h

Description: Some constants about Protocol 7 (c0.30)

*/


#pragma once

#include "compability_layer.h"

#define C2S_IDENTIFY        0x00 // Shared, server side sends server name and motd instead of player name and hash
#define C2S_SET_BLOCK       0x05
#define C2S_POSITION        0x08
#define C2S_MESSAGE         0x0d

#define S2C_IDENTIFY        0x00
#define S2C_LEVEL_INIT      0x02
#define S2C_LEVEL_DATA      0x03
#define S2C_LEVEL_FINAL     0x04
#define S2C_SPAWNPLAYER     0x07
#define S2C_DISCONNECT      0x0e

#define MC_MAXPLAYERS 16
#define MC_MAXPACKET (1024 + 131)

int getPacketSize(int packet);
int isValidPacket(int packet);

typedef enum
{
    BLOCK_AIR = 0,
    BLOCK_STONE,
    BLOCK_GRASS,
    BLOCK_DIRT,
    BLOCK_COBBLESTONE,
    BLOCK_PLANKS,
    BLOCK_SAPLING,
    BLOCK_BEDROCK,
    BLOCK_WATER_FLOWING,
    BLOCK_WATER,
    BLOCK_LAVA_FLOWING,
    BLOCK_LAVA,
    BLOCK_SAND,
    BLOCK_GRAVEL,
    BLOCK_GOLDORE,
    BLOCK_IRONORE,
    BLOCK_COALORE,
    BLOCK_LOG,
    BLOCK_LEAVES,
    BLOCK_SPONGE,
    BLOCK_GLASS,
    BLOCK_REDWOOL,
    BLOCK_ORANGEWOOL,
    BLOCK_YELLOWWOOL,
    BLOCK_CHARTREUSEWOOL,
    BLOCK_GREENWOOL,
    BLOCK_SPRINGGREENNWOOL,
    BLOCK_CYAHWOOL,
    BLOCK_CAPRIWOOL,
    BLOCK_ULTIMARINEWOOL,
    BLOCK_PURPLEWOOL,
    BLOCK_VIOLETWOOL,
    BLOCK_MAGENTAWOOL,
    BLOCK_ROSEWOOL,
    BLOCK_DARKGRAYWOOL,
    BLOCK_LIGHTGRAYWOOL,
    BLOCK_WOOL,
    BLOCK_FLOWER,
    BLOCK_ROSE,
    BLOCK_BROWNMUSHROOM,
    BLOCK_REDMUSHROOM,
    BLOCK_GOLD,
    BLOCK_IRON,
    BLOCK_DOUBLESLAB,
    BLOCK_SLAB,
    BLOCK_BRICKS,
    BLOCK_TNT,
    BLOCK_BOOKSHELF,
    BLOCK_MOSSYCOBBLESTONE,
    BLOCK_OBSIDIAN,
    BLOCK_COUNT = 50 // If you count air as block it's 50
} BlockType;

typedef enum
{
    WORLD_FLAT = 0
} WorldType;

typedef enum 
{
    STATUS_CONNECTING = 0x00,
    STATUS_CONNCONFIRMED, // Connection success, loading network game...
    STATUS_SPAWNED 
} PlayerState;

typedef struct 
{
    socket_t socket;
    uint8_t buff[MC_MAXPACKET];
    int used;
    struct sockaddr_in netInfo;
    uint8_t username[17];
    PlayerState state;
} Client;

extern Client clients[MC_MAXPLAYERS];