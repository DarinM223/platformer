#include "tiles.h"

static const int32_t mapping[][2] = {
    ['G'] = {2, 43},    ['['] = {518, 138}, [']'] = {0, 138},
    ['='] = {236, 493}, ['D'] = {98, 305},  ['~'] = {567, 45},
    ['w'] = {567, 90},  ['^'] = {1030, 45},
};

int tilemap_load(components *c, SDL_Texture *texture, char const *map_path,
                 int32_t tile_width, int32_t tile_height)
{
    FILE *fp = fopen(map_path, "rb");
    if (!fp) {
        return 1;
    }
    char buf[256];
    size_t tile_idx = 0;
    float x = 0;
    float y = 0;
    while (fgets(buf, 256, fp)) {
        // Load sprites from surface at the given location.
        for (size_t i = 0; i < strlen(buf); ++i) {
            char tile = buf[i];
            if (tile == ' ') {
                continue;
            } else if (tile == '\r' || tile == '\n') {
                break;
            }
            int32_t sprite_x = mapping[(int32_t)tile][0];
            int32_t sprite_y = mapping[(int32_t)tile][1];
            // Load tile sprite rect from tile number.
            // If tile doesn't exist (both zeroed), then skip the tile.
            if ((sprite_x || sprite_y) &&
                bitset_next_unset_bit(&c->position_bits, &tile_idx)) {
                bitset_set(&c->position_bits, tile_idx);
                c->position_list[tile_idx] = (position){.x = x, .y = y};
                c->sprite_list[tile_idx] = (struct sprite){
                    .texture = texture,
                    .clip = {.x = sprite_x,
                             .y = sprite_y,
                             .w = tile_width,
                             .h = tile_height},
                    .width = tile_width,
                    .height = tile_height,
                };
                c->rect_collider_list[tile_idx] = (rect_collider){
                    .x = 0, .y = 0, .w = tile_width, .h = tile_height};
                bitset_set(&c->sprite_bits, tile_idx);
                bitset_set(&c->rect_collider_bits, tile_idx);
                bitset_set(&c->rigid_bits, tile_idx);
            }
            x += tile_width;
        }
        x = 0;
        y += tile_height;
    }
    fclose(fp);
    return 0;
}
