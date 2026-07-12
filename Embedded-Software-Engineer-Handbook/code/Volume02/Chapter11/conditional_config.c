#include <stdint.h>

#define FEATURE_DIAGNOSTICS 1

#if (FEATURE_DIAGNOSTICS != 0) && (FEATURE_DIAGNOSTICS != 1)
#error "FEATURE_DIAGNOSTICS must be 0 or 1"
#endif

static uint32_t diagnostic_value(void)
{
#if FEATURE_DIAGNOSTICS
    return UINT32_C(42);
#else
    return UINT32_C(0);
#endif
}

int main(void)
{
    return (diagnostic_value() == UINT32_C(42)) ? 0 : 1;
}
