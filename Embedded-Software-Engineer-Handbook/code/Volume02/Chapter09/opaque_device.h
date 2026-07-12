#ifndef HANDBOOK_OPAQUE_DEVICE_H
#define HANDBOOK_OPAQUE_DEVICE_H

#include <stdint.h>

struct opaque_device;

const struct opaque_device *opaque_device_default(void);
uint32_t opaque_device_identifier(const struct opaque_device *device);

#endif
