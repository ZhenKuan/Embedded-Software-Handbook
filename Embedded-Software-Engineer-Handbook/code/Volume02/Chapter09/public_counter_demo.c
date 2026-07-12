#include "public_counter.h"

int main(void)
{
    public_counter_increment();

    return (public_counter_value == UINT32_C(1)) ? 0 : 1;
}
