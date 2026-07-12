#include <stddef.h>
#include <stdint.h>

struct buffer_view {
    uint8_t *data;
    size_t size;
};

int main(void)
{
    uint8_t storage[] = {UINT8_C(10), UINT8_C(20)};
    const struct buffer_view original = {
        .data = storage,
        .size = sizeof(storage)
    };
    struct buffer_view copy = original;

    copy.data[0] = UINT8_C(99);
    copy.size = 1U;

    if ((storage[0] != UINT8_C(99)) ||
        (original.data[0] != UINT8_C(99))) {
        return 1;
    }

    if ((original.size != 2U) || (copy.size != 1U)) {
        return 2;
    }

    return 0;
}
