#include <stdatomic.h>
#include <stdint.h>

#if defined(__STDC_NO_ATOMICS__)
#error "This example requires C17 atomic support"
#endif

int main(void)
{
    atomic_uint_least32_t counter;
    uint_least32_t previous;

    atomic_init(&counter, UINT32_C(0));
    previous = atomic_fetch_add_explicit(
        &counter,
        UINT32_C(1),
        memory_order_relaxed);

    if (previous != UINT32_C(0)) {
        return 1;
    }

    if (atomic_load_explicit(&counter, memory_order_relaxed) !=
        UINT32_C(1)) {
        return 2;
    }

    return 0;
}
