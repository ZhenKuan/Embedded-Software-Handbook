#include <stddef.h>
#include <stdint.h>

enum sum_status {
    SUM_STATUS_OK = 0,
    SUM_STATUS_INVALID_ARGUMENT,
    SUM_STATUS_OVERFLOW
};

static enum sum_status sum_u16(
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
    const uint16_t values[] = {100U, 200U, 300U};
    const size_t value_count = sizeof(values) / sizeof(values[0]);
    uint32_t sum = 99U;

    if (sum_u16(values, value_count, &sum) != SUM_STATUS_OK) {
        return 1;
    }

    if (sum != 600U) {
        return 2;
    }

    if (sum_u16(NULL, 0U, &sum) != SUM_STATUS_OK) {
        return 3;
    }

    if (sum != 0U) {
        return 4;
    }

    if (sum_u16(NULL, 1U, &sum) !=
        SUM_STATUS_INVALID_ARGUMENT) {
        return 5;
    }

    return 0;
}
