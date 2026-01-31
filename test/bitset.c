#undef NDEBUG
#include <assert.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

int test_bitset(void)
{
    signal(SIGABRT, exit);
    printf("Hello\n");
    assert(false && "Fail");
    printf("World\n");
    return 0;
}