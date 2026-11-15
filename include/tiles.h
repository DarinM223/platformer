#ifndef TILES_H
#define TILES_H

#include "ecs.h"
#include <SDL3/SDL.h>

#define TILE_WIDTH 42
#define TILE_HEIGHT 42

int tilemap_load(components *c, SDL_Texture *texture, char const *map_path,
                 int32_t tile_width, int32_t tile_height);

#endif // TILES_H