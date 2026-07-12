#include <stdint.h>

static uint32_t read_once(volatile const uint32_t *source)
{
    return *source;
}

int main(void)
{
    volatile uint32_t observed_value = UINT32_C(7);
    const uint32_t snapshot = read_once(&observed_value);

    if (snapshot != UINT32_C(7)) {
        return 1;
    }

    return 0;
}
