#include "opaque_device.h"

#include <stddef.h>

struct opaque_device {
    uint32_t identifier;
};

static const struct opaque_device default_device = {
    .identifier = UINT32_C(42)
};

const struct opaque_device *opaque_device_default(void)
{
    return &default_device;
}

uint32_t opaque_device_identifier(const struct opaque_device *device)
{
    return (device != NULL) ? device->identifier : UINT32_C(0);
}
