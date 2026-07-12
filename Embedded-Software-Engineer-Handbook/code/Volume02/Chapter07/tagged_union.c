#include <stdbool.h>
#include <stdint.h>

enum event_kind {
    EVENT_KIND_NONE = 0,
    EVENT_KIND_SAMPLE,
    EVENT_KIND_FAULT
};

struct sample_event {
    uint16_t channel;
    int32_t value;
};

struct fault_event {
    uint32_t code;
};

struct event {
    enum event_kind kind;
    union {
        struct sample_event sample;
        struct fault_event fault;
    } data;
};

static bool event_is_valid(const struct event *event)
{
    if (event == NULL) {
        return false;
    }

    switch (event->kind) {
        case EVENT_KIND_NONE:
            return true;

        case EVENT_KIND_SAMPLE:
            return event->data.sample.channel < UINT16_C(16);

        case EVENT_KIND_FAULT:
            return event->data.fault.code != UINT32_C(0);

        default:
            return false;
    }
}

int main(void)
{
    const struct event event = {
        .kind = EVENT_KIND_SAMPLE,
        .data.sample = {
            .channel = UINT16_C(3),
            .value = -INT32_C(10)
        }
    };

    return event_is_valid(&event) ? 0 : 1;
}
