#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum encode_status {
    ENCODE_STATUS_OK = 0,
    ENCODE_STATUS_INVALID_ARGUMENT,
    ENCODE_STATUS_PAYLOAD_TOO_LARGE,
    ENCODE_STATUS_OUTPUT_TOO_SMALL
};

/*
 * Contract:
 * - payload may be NULL only when payload_size is zero.
 * - output and output_size point to writable live objects.
 * - payload storage does not overlap the output range written on success.
 * - on failure, output_size and output are unchanged.
 */
static enum encode_status encode_frame(
    uint8_t identifier,
    const uint8_t *payload,
    size_t payload_size,
    uint8_t *output,
    size_t output_capacity,
    size_t *output_size)
{
    size_t required_size;

    if ((output == NULL) || (output_size == NULL)) {
        return ENCODE_STATUS_INVALID_ARGUMENT;
    }

    if ((payload == NULL) && (payload_size != 0U)) {
        return ENCODE_STATUS_INVALID_ARGUMENT;
    }

    if (payload_size > UINT8_MAX) {
        return ENCODE_STATUS_PAYLOAD_TOO_LARGE;
    }

    required_size = 3U + payload_size;
    if (required_size > output_capacity) {
        return ENCODE_STATUS_OUTPUT_TOO_SMALL;
    }

    output[0] = UINT8_C(0xA5);
    output[1] = identifier;
    output[2] = (uint8_t)payload_size;

    if (payload_size != 0U) {
        (void)memcpy(&output[3], payload, payload_size);
    }

    *output_size = required_size;
    return ENCODE_STATUS_OK;
}

int main(void)
{
    const uint8_t first_payload[] = {1U, 2U};
    const uint8_t second_payload[] = {9U};
    uint8_t first_output[5] = {0U};
    uint8_t second_output[4] = {0U};
    size_t first_size = 0U;
    size_t second_size = 0U;

    if (encode_frame(
            7U,
            first_payload,
            sizeof(first_payload),
            first_output,
            sizeof(first_output),
            &first_size) != ENCODE_STATUS_OK) {
        return 1;
    }

    if (encode_frame(
            8U,
            second_payload,
            sizeof(second_payload),
            second_output,
            sizeof(second_output),
            &second_size) != ENCODE_STATUS_OK) {
        return 2;
    }

    if ((first_size != sizeof(first_output)) ||
        (first_output[1] != 7U) ||
        (first_output[4] != 2U)) {
        return 3;
    }

    if ((second_size != sizeof(second_output)) ||
        (second_output[1] != 8U) ||
        (second_output[3] != 9U)) {
        return 4;
    }

    return 0;
}
