#include <stddef.h>
#include <stdint.h>

#define ARRAY_COUNT(array_) (sizeof(array_) / sizeof((array_)[0]))

int main(void)
{
    const uint16_t values[] = {UINT16_C(1), UINT16_C(2), UINT16_C(3)};
    const size_t count = ARRAY_COUNT(values);

    return (count == 3U) ? 0 : 1;
}
