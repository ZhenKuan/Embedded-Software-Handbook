#include "public_counter.h"

uint32_t public_counter_value = UINT32_C(0);

void public_counter_increment(void)
{
    ++public_counter_value;
}
