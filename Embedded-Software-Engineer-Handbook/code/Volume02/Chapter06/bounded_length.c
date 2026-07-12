#include <stddef.h>

enum length_status {
    LENGTH_STATUS_OK = 0,
    LENGTH_STATUS_INVALID_ARGUMENT,
    LENGTH_STATUS_UNTERMINATED
};

static enum length_status c_string_length_bounded(
    const char *text,
    size_t accessible_count,
    size_t *length)
{
    size_t index;

    if ((text == NULL) || (length == NULL)) {
        return LENGTH_STATUS_INVALID_ARGUMENT;
    }

    for (index = 0U; index < accessible_count; ++index) {
        if (text[index] == '\0') {
            *length = index;
            return LENGTH_STATUS_OK;
        }
    }

    return LENGTH_STATUS_UNTERMINATED;
}

int main(void)
{
    const char terminated[] = {'o', 'k', '\0', 'x'};
    const char unterminated[] = {'b', 'a', 'd'};
    size_t length = 99U;

    if (c_string_length_bounded(
            terminated,
            sizeof(terminated),
            &length) != LENGTH_STATUS_OK) {
        return 1;
    }

    if (length != 2U) {
        return 2;
    }

    length = 99U;
    if (c_string_length_bounded(
            unterminated,
            sizeof(unterminated),
            &length) != LENGTH_STATUS_UNTERMINATED) {
        return 3;
    }

    if (length != 99U) {
        return 4;
    }

    return 0;
}
