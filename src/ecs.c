#include "ecs.h"

void components_deinit(components *c)
{
    COMPONENT_FOREACH(c, position, item)
    {
        (void)item;
    }
    free(c->position_bits.array);
}