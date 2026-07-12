#include <stdint.h>

static uint32_t counter_value;

static void counter_increment(void)
{
    ++counter_value;
}

int main(void)
{
    counter_increment();
    counter_increment();

    return (counter_value == UINT32_C(2)) ? 0 : 1;
}
