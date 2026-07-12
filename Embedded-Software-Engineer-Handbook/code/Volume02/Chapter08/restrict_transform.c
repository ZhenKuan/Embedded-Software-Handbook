#include <stddef.h>
#include <stdint.h>

static void add_arrays(
    uint32_t *restrict output,
    const uint32_t *restrict left,
    const uint32_t *restrict right,
    size_t count)
{
    size_t index;

    for (index = 0U; index < count; ++index) {
        output[index] = left[index] + right[index];
    }
}

int main(void)
{
    const uint32_t left[] = {UINT32_C(1), UINT32_C(2)};
    const uint32_t right[] = {UINT32_C(10), UINT32_C(20)};
    uint32_t output[2] = {UINT32_C(0), UINT32_C(0)};

    add_arrays(output, left, right, 2U);

    if ((output[0] != UINT32_C(11)) ||
        (output[1] != UINT32_C(22))) {
        return 1;
    }

    return 0;
}
