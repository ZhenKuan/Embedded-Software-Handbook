#include "opaque_device.h"

int main(void)
{
    const struct opaque_device *const device = opaque_device_default();

    return (opaque_device_identifier(device) == UINT32_C(42)) ? 0 : 1;
}
