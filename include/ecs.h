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

#define CMF_INTERSECT(C, E)                                                    \
    , bitset_inplace_intersection(_cmf_s.bits, &(C)->E##_bits)

#define COMPONENT_MANY_FOREACH(C, ITEM, E, ...)                                \
    for (struct {                                                              \
             bitset_t *bits;                                                   \
             int once;                                                         \
         } _cmf_s = {.bits = NULL, .once = 1};                                 \
         _cmf_s.once && (_cmf_s.bits = bitset_copy(&(C)->E##_bits)             \
                             CMF_MAP(CMF_INTERSECT, C, __VA_ARGS__),           \
                        1);                                                    \
         (bitset_free(_cmf_s.bits), _cmf_s.once = 0))                          \
        for (size_t _i_ = 0; bitset_next_set_bit(_cmf_s.bits, &_i_); ++_i_)    \
            for (struct {                                                      \
                     int once;                                                 \
                     CMF_MAP(CMF_FIELD, C, E, __VA_ARGS__)                     \
                 } ITEM = {.once = 1 CMF_MAP(CMF_VALUE, C, E, __VA_ARGS__)};   \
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
} components;

extern components g_components;

void components_deinit(components *c);

#endif // ECS_H