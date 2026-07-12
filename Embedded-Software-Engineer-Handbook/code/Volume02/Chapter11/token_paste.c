#include <stdint.h>

#define DECLARE_COUNTER(name_) uint32_t counter_##name_

DECLARE_COUNTER(received) = UINT32_C(0);

int main(void)
{
    ++counter_received;

    return (counter_received == UINT32_C(1)) ? 0 : 1;
}
