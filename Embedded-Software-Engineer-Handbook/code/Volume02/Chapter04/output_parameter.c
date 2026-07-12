#include <stddef.h>
#include <stdint.h>

enum add_status {
    ADD_STATUS_OK = 0,
    ADD_STATUS_INVALID_ARGUMENT,
    ADD_STATUS_OVERFLOW
};

static uint32_t change_local_copy(uint32_t value)
{
    value = 9U;
    return value;
}

static enum add_status add_u32_checked(
    uint32_t left,
    uint32_t right,
    uint32_t *result)
{
    uint32_t sum;

    if (result == NULL) {
        return ADD_STATUS_INVALID_ARGUMENT;
    }

    if (right > (UINT32_MAX - left)) {
        return ADD_STATUS_OVERFLOW;
    }

    sum = left + right;
    *result = sum;
    return ADD_STATUS_OK;
}

int main(void)
{
    const uint32_t caller_value = 5U;
    uint32_t result = 123U;
    enum add_status status;

    if (change_local_copy(caller_value) != 9U) {
        return 1;
    }

    if (caller_value != 5U) {
        return 2;
    }

    status = add_u32_checked(20U, 22U, &result);
    if ((status != ADD_STATUS_OK) || (result != 42U)) {
        return 3;
    }

    result = 123U;
    status = add_u32_checked(UINT32_MAX, 1U, &result);
    if ((status != ADD_STATUS_OVERFLOW) || (result != 123U)) {
        return 4;
    }

    if (add_u32_checked(1U, 2U, NULL) !=
        ADD_STATUS_INVALID_ARGUMENT) {
        return 5;
    }

    return 0;
}
