#include <stddef.h>
#include <stdint.h>

enum parse_status {
    PARSE_STATUS_OK = 0,
    PARSE_STATUS_INVALID_ARGUMENT,
    PARSE_STATUS_WRONG_SIZE,
    PARSE_STATUS_BAD_MARKER
};

static enum parse_status parse_measurement(
    const uint8_t *message,
    size_t message_size,
    uint16_t *measurement)
{
    uint32_t assembled;

    if ((message == NULL) || (measurement == NULL)) {
        return PARSE_STATUS_INVALID_ARGUMENT;
    }

    if (message_size != 3U) {
        return PARSE_STATUS_WRONG_SIZE;
    }

    if (message[0] != UINT8_C(0xA5)) {
        return PARSE_STATUS_BAD_MARKER;
    }

    assembled = ((uint32_t)message[1] << 8U) |
                (uint32_t)message[2];
    *measurement = (uint16_t)assembled;
    return PARSE_STATUS_OK;
}

int main(void)
{
    const uint8_t valid_message[] = {
        UINT8_C(0xA5),
        UINT8_C(0x12),
        UINT8_C(0x34)
    };
    const uint8_t invalid_message[] = {
        UINT8_C(0x00),
        UINT8_C(0x12),
        UINT8_C(0x34)
    };
    uint16_t measurement = UINT16_C(0xFFFF);

    if (parse_measurement(
            valid_message,
            sizeof(valid_message),
            &measurement) != PARSE_STATUS_OK) {
        return 1;
    }

    if (measurement != UINT16_C(0x1234)) {
        return 2;
    }

    measurement = UINT16_C(0xFFFF);
    if (parse_measurement(
            invalid_message,
            sizeof(invalid_message),
            &measurement) != PARSE_STATUS_BAD_MARKER) {
        return 3;
    }

    if (measurement != UINT16_C(0xFFFF)) {
        return 4;
    }

    return 0;
}
