#include <stdbool.h>
#include <stdatomic.h>

#if defined(__STDC_NO_ATOMICS__)
#error "This example requires C17 atomic support"
#endif

enum task_state {
    TASK_STATE_IDLE = 0,
    TASK_STATE_RUNNING = 1,
    TASK_STATE_STOPPING = 2
};

static bool try_start(atomic_int *state)
{
    int expected = TASK_STATE_IDLE;

    return atomic_compare_exchange_strong_explicit(
        state,
        &expected,
        TASK_STATE_RUNNING,
        memory_order_acq_rel,
        memory_order_acquire);
}

int main(void)
{
    atomic_int state;

    atomic_init(&state, TASK_STATE_IDLE);

    if (!try_start(&state)) {
        return 1;
    }

    if (try_start(&state)) {
        return 2;
    }

    if (atomic_load_explicit(&state, memory_order_acquire) !=
        TASK_STATE_RUNNING) {
        return 3;
    }

    return 0;
}
