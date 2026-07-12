#include <stddef.h>
#include <stdint.h>

static uint32_t sum_values(const uint16_t *values, size_t count)
{
    uint32_t sum = 0U;
    size_t index;

    for (index = 0U; index < count; ++index) {
        sum += (uint32_t)values[index];
    }

    return sum;
}

int main(void)
{
    uint16_t values[] = {UINT16_C(10), UINT16_C(20)};
    uint16_t *const fixed_view = values;

    fixed_view[0] = UINT16_C(11);

    if (sum_values(fixed_view, sizeof(values) / sizeof(values[0])) !=
        UINT32_C(31)) {
        return 1;
    }

    return 0;
}
