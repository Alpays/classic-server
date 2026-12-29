/*

File: world.h

Description: Functions and info about world generating.

*/

/* 

Info about Minecraft c0.30 world

In c0.30 worlds are stored in a single array, for example a world is 3x3x3 it will be a uint8_t world[3x3x3 (27)]
and the value the index gets is what block it is on that coordinate i.e. air/empty is 0 grass is 2 cobblestone is 4
there are only 50 blocks in this version and protocol expects single byte which is why we are using 8 bit integer.
and we will have to use some maths to extract X,Y,Z info from single dimension array
but it's easy once you learn the logic, we will send what MC Client expects to receive through protocol info.

To make the explanation easier, imagine we have 2D worlds, 4x3 world stored in an array with X and Y coords
We can begin with storing X coordinates world[0] will be (0,0) world[2] will be (2,0 and so on) and x limit is 4 because its 4x3 world
So if we get to world[4] (5th block) that means we cant store (5,0) cuz X limit is 4 that means now Y has been incremented by one
and the formula for that?

X coord = array index % max x coord
Y coord = floor(array index % width)

So in array[5] X is 5/4 = 1, Y is floor(5/4) = 1

in 3D World it's pretty much same thing, but another coordinate that we also have to extract.

*/

#pragma once

#include "protocol.h"

#include <stdint.h>
#include <stdlib.h>

typedef struct {
    int width;          /* Max X Coord */
    int height;         /* Max Y Coord */
    int length;         /* Max Z Coord */
    uint8_t* blocks;
} World;

int worldIsInBounds(const World* w, int x, int y, int z);
int worldGetBlock(const World* w, int x, int y, int z);
int worldCreate(World* w, WorldType type, int X_MAX, int Y_MAX, int Z_MAX);
void worldSetBlock(World *w, int x, int y, int z, uint8_t block);