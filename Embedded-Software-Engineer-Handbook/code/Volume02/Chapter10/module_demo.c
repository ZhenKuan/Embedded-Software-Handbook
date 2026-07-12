#include "module.h"

int main(void)
{
    module_set_value(UINT32_C(42));

    return (module_get_value() == UINT32_C(42)) ? 0 : 1;
}
