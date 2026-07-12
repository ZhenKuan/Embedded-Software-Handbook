#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

enum format_status {
    FORMAT_STATUS_OK = 0,
    FORMAT_STATUS_INVALID_ARGUMENT,
    FORMAT_STATUS_ENCODING_ERROR,
    FORMAT_STATUS_TRUNCATED
};

static enum format_status format_sensor_value(
    char *destination,
    size_t destination_capacity,
    uint32_t value)
{
    int result;

    if (destination == NULL) {
        return FORMAT_STATUS_INVALID_ARGUMENT;
    }

    if (destination_capacity == 0U) {
        return FORMAT_STATUS_TRUNCATED;
    }

    result = snprintf(
        destination,
        destination_capacity,
        "sensor=%" PRIu32,
        value);

    if (result < 0) {
        return FORMAT_STATUS_ENCODING_ERROR;
    }

    if ((size_t)result >= destination_capacity) {
        return FORMAT_STATUS_TRUNCATED;
    }

    return FORMAT_STATUS_OK;
}

int main(void)
{
    char output[16];

    if (format_sensor_value(output, sizeof(output), UINT32_C(42)) !=
        FORMAT_STATUS_OK) {
        return 1;
    }

    if ((output[0] != 's') ||
        (output[8] != '2') ||
        (output[9] != '\0')) {
        return 2;
    }

    return 0;
}
