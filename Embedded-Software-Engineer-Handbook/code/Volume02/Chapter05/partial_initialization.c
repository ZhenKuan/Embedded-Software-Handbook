#include <stddef.h>
#include <stdint.h>

int main(void)
{
    const uint16_t values[5] = {7U, 8U};
    const uint8_t flags[8] = {
        [3] = 1U,
        [7] = 2U
    };
    size_t index;

    if ((values[0] != 7U) || (values[1] != 8U)) {
        return 1;
    }

    for (index = 2U; index < (sizeof(values) / sizeof(values[0])); ++index) {
        if (values[index] != 0U) {
            return 2;
        }
    }

    if ((flags[3] != 1U) || (flags[7] != 2U)) {
        return 3;
    }

    if ((flags[0] != 0U) || (flags[6] != 0U)) {
        return 4;
    }

    return 0;
}
