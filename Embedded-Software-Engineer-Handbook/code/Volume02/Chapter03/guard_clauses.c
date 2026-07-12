#include <stddef.h>
#include <stdint.h>

enum percentage_status {
    PERCENTAGE_STATUS_OK = 0,
    PERCENTAGE_STATUS_INVALID_ARGUMENT,
    PERCENTAGE_STATUS_RANGE_ERROR
};

static enum percentage_status percentage_from_i32(
    int32_t input,
    uint8_t *output)
{
    uint8_t converted;

    if (output == NULL) {
        return PERCENTAGE_STATUS_INVALID_ARGUMENT;
    }

    if ((input < 0) || (input > 100)) {
        return PERCENTAGE_STATUS_RANGE_ERROR;
    }

    converted = (uint8_t)input;
    *output = converted;
    return PERCENTAGE_STATUS_OK;
}

int main(void)
{
    uint8_t output = 77U;

    if (percentage_from_i32(42, &output) != PERCENTAGE_STATUS_OK) {
        return 1;
    }

    if (output != 42U) {
        return 2;
    }

    output = 77U;
    if (percentage_from_i32(-1, &output) !=
        PERCENTAGE_STATUS_RANGE_ERROR) {
        return 3;
    }

    if (output != 77U) {
        return 4;
    }

    if (percentage_from_i32(10, NULL) !=
        PERCENTAGE_STATUS_INVALID_ARGUMENT) {
        return 5;
    }

    return 0;
}
