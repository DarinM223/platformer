#ifndef ECS_H
#define ECS_H

#include "bitset.h"
#include <stdint.h>

#define MAX_ENTITIES (1 << 12)
#define COMPONENT_FOREACH(C, E, I)                                             \
    for (size_t _keep_ = 1, _i_ = 0;                                           \
         _keep_ && bitset_next_set_bit(&(C)->E##_##bits, &_i_);                \
         _keep_ = !_keep_, _i_++)                                              \
        for (E I = (C)->E##_##list[_i_]; _keep_; _keep_ = !_keep_)
#define BITSET_SIZE                                                            \
    ((MAX_ENTITIES + sizeof(uint64_t) * 8 - 1) / (sizeof(uint64_t) * 8))

inline bool bitset_next_unset_bit(const bitset_t *bitset, size_t *i)
{
    size_t x = *i / 64;
    if (x >= bitset->arraysize) {
        return false;
    }
    uint64_t w = ~bitset->array[x];
    w >>= (*i & 63);
    if (w != 0) {
        *i += cbitset_trailing_zeroes(w);
        return true;
    }
    x++;
    while (x < bitset->arraysize) {
        w = ~bitset->array[x];
        if (w != 0) {
            *i = x * 64 + cbitset_trailing_zeroes(w);
            return true;
        }
        x++;
    }
    return false;
}

typedef struct position {
    float x;
    float y;
    float vel_x;
    float vel_y;
} position;

typedef struct components {
    position position_list[MAX_ENTITIES];
    bitset_t position_bits;
    bitset_t player_bits;
    bitset_t gravity_bits;
} components;

extern components g_components;

void player_system(components *c);
void gravity_system(components *c);

void components_deinit(components *c);

#endif // ECS_H