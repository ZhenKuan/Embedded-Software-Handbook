#include <stddef.h>
#include <stdint.h>

enum access_status {
    ACCESS_STATUS_OK = 0,
    ACCESS_STATUS_INVALID_ARGUMENT,
    ACCESS_STATUS_OUT_OF_RANGE
};

static enum access_status array_get_u16(
    const uint16_t *values,
    size_t element_count,
    size_t index,
    uint16_t *value)
{
    if ((values == NULL) || (value == NULL)) {
        return ACCESS_STATUS_INVALID_ARGUMENT;
    }

    if (index >= element_count) {
        return ACCESS_STATUS_OUT_OF_RANGE;
    }

    *value = values[index];
    return ACCESS_STATUS_OK;
}

int main(void)
{
    const uint16_t values[] = {11U, 22U, 33U};
    const size_t value_count = sizeof(values) / sizeof(values[0]);
    uint16_t value = 99U;

    if (array_get_u16(values, value_count, 1U, &value) !=
        ACCESS_STATUS_OK) {
        return 1;
    }

    if (value != 22U) {
        return 2;
    }

    value = 99U;
    if (array_get_u16(values, value_count, value_count, &value) !=
        ACCESS_STATUS_OUT_OF_RANGE) {
        return 3;
    }

    if (value != 99U) {
        return 4;
    }

    return 0;
}
