#include <stdint.h>

#define CLEAR_FLAGS(value_) \
    do {                    \
        (value_) = 0U;      \
    } while (0)

int main(void)
{
    uint32_t flags = UINT32_C(0x55);

    CLEAR_FLAGS(flags);

    return (flags == UINT32_C(0)) ? 0 : 1;
}
