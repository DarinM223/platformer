#undef NDEBUG
#include "bitset.h"
#include "ecs.h"
#include <assert.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

int test_bitset(void)
{
    const size_t size = 1024;
    signal(SIGABRT, exit);
    bitset_t *bits = bitset_create_with_capacity(size);
    assert(bits != NULL && "allocation failed");
    size_t i = 0;
    for (size_t j = 0; j < size; i = 0, ++j) {
        assert(bitset_next_unset_bit(bits, &i));
        printf("i: %zu\n", i);
        assert(i == j);
        bitset_set(bits, j);
    }
    assert(!bitset_next_unset_bit(bits, &i));
    bitset_free(bits);
    return 0;
}