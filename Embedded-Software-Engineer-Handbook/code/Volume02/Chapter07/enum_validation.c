#include <stdbool.h>
#include <stdint.h>

enum command {
    COMMAND_STOP = 0,
    COMMAND_START = 1,
    COMMAND_RESET = 2
};

static bool command_from_wire(uint32_t wire_value, enum command *command)
{
    if (command == NULL) {
        return false;
    }

    switch (wire_value) {
        case UINT32_C(0):
            *command = COMMAND_STOP;
            return true;

        case UINT32_C(1):
            *command = COMMAND_START;
            return true;

        case UINT32_C(2):
            *command = COMMAND_RESET;
            return true;

        default:
            return false;
    }
}

int main(void)
{
    enum command command = COMMAND_STOP;

    if (!command_from_wire(UINT32_C(2), &command)) {
        return 1;
    }

    if (command != COMMAND_RESET) {
        return 2;
    }

    if (command_from_wire(UINT32_C(99), &command)) {
        return 3;
    }

    return 0;
}
