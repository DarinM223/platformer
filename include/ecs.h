#ifndef ECS_H
#define ECS_H

#include "bitset.h"
#include <stdint.h>

#define MAX_ENTITIES 1000
#define COMPONENT_FOREACH(C, E, I)                                             \
    for (size_t _keep_ = 1, _i_ = 0;                                           \
         _keep_ && bitset_next_set_bit(&(C)->E##_##bits, &_i_);                \
         _keep_ = !_keep_, _i_++)                                              \
        for (E I = (C)->E##_##list[_i_]; _keep_; _keep_ = !_keep_)

// #define foreach(item, array) \
//     for(int keep = 1, \
//             count = 0,\
//             size = sizeof (array) / sizeof *(array); \
//         keep && count != size; \
//         keep = !keep, count++) \
//       for(item = (array) + count; keep; keep = !keep)

typedef struct position {
    int32_t x;
    int32_t y;
} position;

typedef struct components {
    position position_list[MAX_ENTITIES];
    bitset_t position_bits;
} components;

void components_deinit(components *c);

#endif // ECS_H