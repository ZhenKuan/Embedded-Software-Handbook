#include "module.h"

static uint32_t module_value;

void module_set_value(uint32_t value)
{
    module_value = value;
}

uint32_t module_get_value(void)
{
    return module_value;
}
