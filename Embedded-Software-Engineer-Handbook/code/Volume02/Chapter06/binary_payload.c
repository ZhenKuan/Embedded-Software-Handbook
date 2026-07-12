#include <stddef.h>
#include <stdint.h>

static size_t count_until_zero(
    const uint8_t *payload,
    size_t payload_size)
{
    size_t index;

    for (index = 0U; index < payload_size; ++index) {
        if (payload[index] == 0U) {
            return index;
        }
    }

    return payload_size;
}

int main(void)
{
    const uint8_t payload[] = {0x41U, 0x00U, 0x42U, 0x43U};
    const size_t payload_size = sizeof(payload);

    if (payload_size != 4U) {
        return 1;
    }

    if (count_until_zero(payload, payload_size) != 1U) {
        return 2;
    }

    if (payload[2] != 0x42U) {
        return 3;
    }

    return 0;
}
