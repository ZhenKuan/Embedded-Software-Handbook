#include <stdbool.h>
#include <stdint.h>

struct sensor_record {
    uint32_t sequence;
    int32_t value;
    bool valid;
};

int main(void)
{
    const struct sensor_record source = {
        .sequence = UINT32_C(7),
        .value = -INT32_C(25),
        .valid = true
    };
    struct sensor_record copy = source;

    copy.sequence = UINT32_C(8);

    if ((source.sequence != UINT32_C(7)) ||
        (source.value != -INT32_C(25)) ||
        (!source.valid)) {
        return 1;
    }

    if (copy.sequence != UINT32_C(8)) {
        return 2;
    }

    return 0;
}
