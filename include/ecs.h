#ifndef ECS_H
#define ECS_H

#include "bitset.h"
#include <SDL3/SDL.h>
#include <stdint.h>

#define MAX_ENTITIES (1 << 12)
#define COMPONENT_FOREACH(C, E, L, I)                                          \
    for (size_t _keep_ = 1, _i_ = 0;                                           \
         _keep_ && bitset_next_set_bit(&(C)->E##_##bits, &_i_);                \
         _keep_ = !_keep_, _i_++)                                              \
        for (L *I = &(C)->L##_##list[_i_]; _keep_; _keep_ = !_keep_)
#define BITSET_SIZE                                                            \
    ((MAX_ENTITIES + sizeof(uint64_t) * 8 - 1) / (sizeof(uint64_t) * 8))

bool bitset_next_unset_bit(bitset_t const *bitset, size_t *i);

typedef struct position {
    float x;
    float y;
    float vel_x;
    float vel_y;
} position;

typedef struct sprite {
    SDL_Texture *texture;
    SDL_Rect clip;
} sprite;

typedef struct components {
    position position_list[MAX_ENTITIES];
    bitset_t position_bits;
    bitset_t player_bits;
    bitset_t gravity_bits;
    bitset_t jumping_bits;
    sprite sprite_list[MAX_ENTITIES];
    bitset_t sprite_bits;
    bitset_t tile_bits;
} components;

extern components g_components;

void components_deinit(components *c);

#endif // ECS_H