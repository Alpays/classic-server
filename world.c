#include "world.h"

int worldIsInBounds(const World* w, int x, int y, int z)
{
    return 
        x >= 0 && x < w->width &&
        y >= 0 && y < w->height &&
        z >= 0 && z < w->length;     
}

int worldGetBlock(const World* w, int x, int y, int z)
{
    if(worldIsInBounds(w,x,y,z))
    {
        return w->blocks[((y * w->length) + z) * w->width + x];
    }
    else return BLOCK_AIR;
}

void worldSetBlock(World *w, int x, int y, int z, uint8_t block)
{
    if (!worldIsInBounds(w, x, y, z))
        return;
    w->blocks[((y * w->length) + z) * w->width + x] = block;
}


int worldCreate(World* w, WorldType type, int X_MAX, int Y_MAX, int Z_MAX)
{
    switch(type)
    {
        case WORLD_FLAT:
        {
            w->width = X_MAX;
            w->height = Y_MAX;
            w->length = Z_MAX;

            w->blocks = malloc(X_MAX * Y_MAX * Z_MAX);
            if(w->blocks == NULL) // Could not allocate memory.
                return -1;
            
            int surface = (Y_MAX / 2) - 1; // Grass block placement.

            for(int y = 0; y < Y_MAX; ++y)
            {
                for(int z = 0; z < Z_MAX; ++z)
                {
                    for(int x = 0; x < X_MAX; ++x)
                    {
                        // So with this nested for loop we will be able to add blocks to index in the right way
                        // We are creating a flat world which is easy, we get middle point in Y coord (height)
                        // Above the middle it will just be air and below that it will be dirt, middle will be grass
                        uint8_t block;
                        if(y < surface) block = BLOCK_DIRT;
                        if(y == surface) block = BLOCK_GRASS;
                        if(y > surface) block = BLOCK_AIR;
                        worldSetBlock(w, x,y,z, block);
                    }
                }
            }

            break;
        }
    }
    return 0;
}