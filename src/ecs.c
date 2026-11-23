#include "ecs.h"
#include <stdint.h>

#define INIT_BITSET(T)                                                         \
    {.array = T##_arr, .arraysize = BITSET_SIZE, .capacity = BITSET_SIZE}

bool bitset_next_unset_bit(bitset_t const *bitset, size_t *i)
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

static uint64_t position_bits_arr[BITSET_SIZE];
static uint64_t velocity_bits_arr[BITSET_SIZE];
static uint64_t player_bits_arr[BITSET_SIZE];
static uint64_t gravity_bits_arr[BITSET_SIZE];
static uint64_t jumping_bits_arr[BITSET_SIZE];
static uint64_t sprite_bits_arr[BITSET_SIZE];
static uint64_t rect_collider_bits_arr[BITSET_SIZE];
static uint64_t rigid_bits_arr[BITSET_SIZE];
static uint64_t pushable_bits_arr[BITSET_SIZE];
static uint64_t visited_bits_arr[BITSET_SIZE];

components g_components = {
    .position_bits = INIT_BITSET(position_bits),
    .velocity_bits = INIT_BITSET(velocity_bits),
    .player_bits = INIT_BITSET(player_bits),
    .gravity_bits = INIT_BITSET(gravity_bits),
    .jumping_bits = INIT_BITSET(jumping_bits),
    .sprite_bits = INIT_BITSET(sprite_bits),
    .rect_collider_bits = INIT_BITSET(rect_collider_bits),
    .rigid_bits = INIT_BITSET(rigid_bits),
    .pushable_bits = INIT_BITSET(pushable_bits),
    .visited_bits = INIT_BITSET(visited_bits),
};

void components_deinit(components *c)
{
    free(c->position_bits.array);
    free(c->velocity_bits.array);
    free(c->player_bits.array);
    free(c->gravity_bits.array);
    free(c->jumping_bits.array);
    free(c->sprite_bits.array);
    free(c->rect_collider_bits.array);
}