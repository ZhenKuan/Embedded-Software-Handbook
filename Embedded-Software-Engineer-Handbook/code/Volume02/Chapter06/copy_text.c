#include <stddef.h>
#include <string.h>

enum copy_status {
    COPY_STATUS_OK = 0,
    COPY_STATUS_INVALID_ARGUMENT,
    COPY_STATUS_INSUFFICIENT_CAPACITY
};

static enum copy_status copy_text(
    char *destination,
    size_t destination_capacity,
    const char *source,
    size_t source_character_count)
{
    if ((destination == NULL) || (source == NULL)) {
        return COPY_STATUS_INVALID_ARGUMENT;
    }

    if (source_character_count >= destination_capacity) {
        return COPY_STATUS_INSUFFICIENT_CAPACITY;
    }

    (void)memmove(destination, source, source_character_count);
    destination[source_character_count] = '\0';
    return COPY_STATUS_OK;
}

int main(void)
{
    const char source[] = "sensor";
    char destination[8] = "old";

    if (copy_text(
            destination,
            sizeof(destination),
            source,
            sizeof(source) - 1U) != COPY_STATUS_OK) {
        return 1;
    }

    if ((destination[0] != 's') ||
        (destination[5] != 'r') ||
        (destination[6] != '\0')) {
        return 2;
    }

    return 0;
}
