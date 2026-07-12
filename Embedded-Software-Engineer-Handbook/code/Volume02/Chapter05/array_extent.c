#include <stddef.h>
#include <stdint.h>

enum sum_status {
    SUM_STATUS_OK = 0,
    SUM_STATUS_INVALID_ARGUMENT,
    SUM_STATUS_OVERFLOW
};

static enum sum_status sum_u16_array(
    const uint16_t *values,
    size_t element_count,
    uint32_t *sum)
{
    uint32_t total = 0U;
    size_t index;

    if (sum == NULL) {
        return SUM_STATUS_INVALID_ARGUMENT;
    }

    if ((values == NULL) && (element_count != 0U)) {
        return SUM_STATUS_INVALID_ARGUMENT;
    }

    for (index = 0U; index < element_count; ++index) {
        const uint32_t value = (uint32_t)values[index];

        if (value > (UINT32_MAX - total)) {
            return SUM_STATUS_OVERFLOW;
        }

        total += value;
    }

    *sum = total;
    return SUM_STATUS_OK;
}

int main(void)
{
    const uint16_t samples[] = {10U, 20U, 30U, 40U};
    const size_t sample_count = sizeof(samples) / sizeof(samples[0]);
    uint32_t sum = 0U;

    if (sum_u16_array(samples, sample_count, &sum) != SUM_STATUS_OK) {
        return 1;
    }

    if (sum != 100U) {
        return 2;
    }

    return 0;
}
