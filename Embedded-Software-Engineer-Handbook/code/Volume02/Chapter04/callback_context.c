#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef bool (*sample_sink_fn)(uint16_t sample, void *context);

enum visit_status {
    VISIT_STATUS_OK = 0,
    VISIT_STATUS_STOPPED,
    VISIT_STATUS_INVALID_ARGUMENT
};

struct sum_context {
    uint32_t sum;
    uint32_t limit;
};

static bool add_below_limit(uint16_t sample, void *context)
{
    struct sum_context *state = context;
    const uint32_t value = (uint32_t)sample;

    if (state == NULL) {
        return false;
    }

    if (state->sum > state->limit) {
        return false;
    }

    if (value > (state->limit - state->sum)) {
        return false;
    }

    state->sum += value;
    return true;
}

static enum visit_status visit_samples(
    const uint16_t *samples,
    size_t sample_count,
    sample_sink_fn sink,
    void *context,
    size_t *accepted_count)
{
    size_t index;

    if ((sink == NULL) || (accepted_count == NULL)) {
        return VISIT_STATUS_INVALID_ARGUMENT;
    }

    if ((samples == NULL) && (sample_count != 0U)) {
        return VISIT_STATUS_INVALID_ARGUMENT;
    }

    for (index = 0U; index < sample_count; ++index) {
        if (!sink(samples[index], context)) {
            *accepted_count = index;
            return VISIT_STATUS_STOPPED;
        }
    }

    *accepted_count = sample_count;
    return VISIT_STATUS_OK;
}

int main(void)
{
    const uint16_t samples[] = {10U, 20U, 30U};
    struct sum_context first = {
        .sum = 0U,
        .limit = 100U
    };
    struct sum_context second = {
        .sum = 0U,
        .limit = 25U
    };
    size_t accepted = 0U;

    if (visit_samples(
            samples,
            sizeof(samples) / sizeof(samples[0]),
            add_below_limit,
            &first,
            &accepted) != VISIT_STATUS_OK) {
        return 1;
    }

    if ((accepted != 3U) || (first.sum != 60U)) {
        return 2;
    }

    if (visit_samples(
            samples,
            sizeof(samples) / sizeof(samples[0]),
            add_below_limit,
            &second,
            &accepted) != VISIT_STATUS_STOPPED) {
        return 3;
    }

    if ((accepted != 1U) || (second.sum != 10U)) {
        return 4;
    }

    return 0;
}
