#include <stdint.h>

static uint32_t next_sequence(void)
{
    static uint32_t sequence;

    ++sequence;
    return sequence;
}

int main(void)
{
    if (next_sequence() != UINT32_C(1)) {
        return 1;
    }

    if (next_sequence() != UINT32_C(2)) {
        return 2;
    }

    return 0;
}
