#ifndef ECS_H
#define ECS_H

#include "bitset.h"
#include <SDL3/SDL.h>
#include <stdint.h>

#define MAX_ENTITIES (1 << 12)
#define MAX_COLLISIONS 4
#define COMPONENT_FOREACH(C, E, L, I)                                          \
    for (size_t _keep_ = 1, _i_ = 0;                                           \
         _keep_ && bitset_next_set_bit(&(C)->E##_##bits, &_i_);                \
         _keep_ = !_keep_, _i_++)                                              \
        for (L *I = &(C)->L##_##list[_i_]; _keep_; _keep_ = !_keep_)
#define BITSET_SIZE                                                            \
    ((MAX_ENTITIES + sizeof(uint64_t) * 8 - 1) / (sizeof(uint64_t) * 8))

// Deferred recursion and rescanning.
#define CMF_EMPTY()
#define CMF_DEFER(id) id CMF_EMPTY()
#define CMF_OBSTRUCT(...) __VA_ARGS__ CMF_DEFER(CMF_EMPTY)()

#define CMF_EVAL(...) CMF_EVAL1(CMF_EVAL1(CMF_EVAL1(__VA_ARGS__)))
#define CMF_EVAL1(...) CMF_EVAL2(CMF_EVAL2(CMF_EVAL2(__VA_ARGS__)))
#define CMF_EVAL2(...) CMF_EVAL3(CMF_EVAL3(CMF_EVAL3(__VA_ARGS__)))
#define CMF_EVAL3(...) CMF_EVAL4(CMF_EVAL4(CMF_EVAL4(__VA_ARGS__)))
#define CMF_EVAL4(...) __VA_ARGS__

// Detect the end marker. Leave CMF_END undefined.
#define CMF_PROBE() ~, 1
#define CMF_CHECK_N(x, n, ...) n
#define CMF_CHECK(...) CMF_CHECK_N(__VA_ARGS__, 0, )

#define CMF_CAT_(a, b) a##b
#define CMF_CAT(a, b) CMF_CAT_(a, b)

#define CMF_IS_END_CMF_END CMF_PROBE()
#define CMF_IS_END(x) CMF_CHECK(CMF_CAT(CMF_IS_END_, x))

#define CMF_MAP(M, C, ...) CMF_EVAL(CMF_MAP_I(M, C, __VA_ARGS__, CMF_END))

#define CMF_MAP_I(M, C, E, ...)                                                \
    CMF_CAT(CMF_MAP_CASE_, CMF_IS_END(E))(M, C, E, __VA_ARGS__)

#define CMF_MAP_CASE_1(M, C, E, ...)
#define CMF_MAP_CASE_0(M, C, E, ...)                                           \
    M(C, E)                                                                    \
    CMF_OBSTRUCT(CMF_MAP_INDIRECT)()(M, C, __VA_ARGS__)

#define CMF_MAP_INDIRECT() CMF_MAP_I

#define CMF_FIELD(C, E) E *E;

#define CMF_VALUE(C, E) , .E = &(C)->E##_list[_i_]

#define CMF_WORD_BOUND(C, E) &&_cmf_word_ < (C)->E##_bits.arraysize

#define CMF_WORD_INTERSECT(C, E) &(C)->E##_bits.array[_cmf_word_]

#define COMPONENT_MANY_FOREACH(C, ITEM, E, ...)                                \
    for (size_t _cmf_word_ = 0;                                                \
         _cmf_word_ <                                                          \
         (C)->E##_bits.arraysize CMF_MAP(CMF_WORD_BOUND, C, __VA_ARGS__);      \
         ++_cmf_word_)                                                         \
        for (unsigned long long _cmf_mask_ =                                   \
                 (unsigned long long)(C)->E##_bits.array[_cmf_word_] CMF_MAP(  \
                     CMF_WORD_INTERSECT, C, __VA_ARGS__);                      \
             _cmf_mask_ != 0; _cmf_mask_ &= _cmf_mask_ - 1ULL)                 \
            for (size_t _i_ = _cmf_word_ * 64 +                                \
                              (size_t)cbitset_trailing_zeroes(_cmf_mask_),     \
                        _cmf_once_ = 1;                                        \
                 _cmf_once_; _cmf_once_ = 0)                                   \
                for (struct {                                                  \
                         int once;                                             \
                         CMF_MAP(CMF_FIELD, C, E, __VA_ARGS__)                 \
                     } ITEM = {.once =                                         \
                                   1 CMF_MAP(CMF_VALUE, C, E, __VA_ARGS__)};   \
                     ITEM.once; ITEM.once = 0)

bool bitset_next_unset_bit(bitset_t const *bitset, size_t *i);

typedef SDL_FPoint position;
typedef SDL_FPoint velocity;
typedef SDL_FRect rect_collider;

typedef struct sprite {
    SDL_Texture *texture;
    SDL_FRect clip;
    float width;
    float height;
    size_t key_frame;
    bool flipped;
} sprite;

typedef enum collision_direction {
    COLLIDE_NONE = 0,
    COLLIDE_LEFT = 1 << 0,  // 0b00000001 (1)
    COLLIDE_RIGHT = 1 << 1, // 0b00000010 (2)
    COLLIDE_UP = 1 << 2,    // 0b00000100 (4)
    COLLIDE_DOWN = 1 << 3,  // 0b00001000 (8)
    COLLIDE_HORIZONTAL = COLLIDE_LEFT | COLLIDE_RIGHT,
    COLLIDE_VERTICAL = COLLIDE_UP | COLLIDE_DOWN
} collision_direction;

typedef struct collides_with {
    size_t entities[MAX_COLLISIONS];
    collision_direction directions[MAX_COLLISIONS];
    position target;
    position clamped_target;
    size_t count;
} collides_with;

typedef struct components {
    position position_list[MAX_ENTITIES];
    bitset_t position_bits;
    velocity velocity_list[MAX_ENTITIES];
    bitset_t velocity_bits;
    bitset_t player_bits;
    bitset_t gravity_bits;
    bitset_t jumping_bits;
    sprite sprite_list[MAX_ENTITIES];
    bitset_t sprite_bits;
    rect_collider rect_collider_list[MAX_ENTITIES];
    bitset_t rect_collider_bits;
    collides_with collides_with_list[MAX_ENTITIES];
    bitset_t collides_with_bits;
} components;

extern components g_components;

void components_deinit(components *c);

#endif // ECS_H