#include "ecs.h"
#include <stdint.h>

#define INIT_BITSET(T)                                                         \
    {.array = T##_arr, .arraysize = BITSET_SIZE, .capacity = BITSET_SIZE}

static uint64_t position_bits_arr[BITSET_SIZE];
static uint64_t player_bits_arr[BITSET_SIZE];
static uint64_t gravity_bits_arr[BITSET_SIZE];

components g_components = {.position_bits = INIT_BITSET(position_bits),
                           .player_bits = INIT_BITSET(player_bits),
                           .gravity_bits = INIT_BITSET(gravity_bits)};

void components_deinit(components *c)
{
    COMPONENT_FOREACH(c, position, item)
    {
        (void)item;
    }
    free(c->position_bits.array);
    free(c->player_bits.array);
    free(c->gravity_bits.array);
}