#include <stdbool.h>
#include <stddef.h>

struct decision_case {
    bool enabled;
    bool primary_ready;
    bool backup_ready;
    bool expected;
};

static bool may_start(
    bool enabled,
    bool primary_ready,
    bool backup_ready)
{
    return enabled && (primary_ready || backup_ready);
}

int main(void)
{
    const struct decision_case cases[] = {
        { false, true, false, false },
        { true, true, false, true },
        { true, false, false, false },
        { true, false, true, true }
    };
    size_t index;

    for (index = 0U; index < (sizeof(cases) / sizeof(cases[0])); ++index) {
        const bool actual = may_start(
            cases[index].enabled,
            cases[index].primary_ready,
            cases[index].backup_ready);

        if (actual != cases[index].expected) {
            return 1;
        }
    }

    return 0;
}
