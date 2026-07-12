#include <stdbool.h>
#include <stddef.h>

enum controller_state {
    CONTROLLER_STATE_OFF = 0,
    CONTROLLER_STATE_STARTING,
    CONTROLLER_STATE_RUNNING,
    CONTROLLER_STATE_FAULT
};

enum controller_event {
    CONTROLLER_EVENT_START = 0,
    CONTROLLER_EVENT_READY,
    CONTROLLER_EVENT_STOP,
    CONTROLLER_EVENT_ERROR,
    CONTROLLER_EVENT_RESET
};

enum step_status {
    STEP_STATUS_OK = 0,
    STEP_STATUS_INVALID_ARGUMENT,
    STEP_STATUS_INVALID_STATE,
    STEP_STATUS_INVALID_EVENT,
    STEP_STATUS_ACTION_FAILED
};

struct controller {
    enum controller_state state;
};

static enum step_status controller_step(
    struct controller *controller,
    enum controller_event event,
    bool action_fails)
{
    enum controller_state next_state;

    if (controller == NULL) {
        return STEP_STATUS_INVALID_ARGUMENT;
    }

    next_state = controller->state;
    switch (controller->state) {
    case CONTROLLER_STATE_OFF:
        if (event != CONTROLLER_EVENT_START) {
            return STEP_STATUS_INVALID_EVENT;
        }
        if (action_fails) {
            return STEP_STATUS_ACTION_FAILED;
        }
        next_state = CONTROLLER_STATE_STARTING;
        break;

    case CONTROLLER_STATE_STARTING:
        if (event == CONTROLLER_EVENT_READY) {
            next_state = CONTROLLER_STATE_RUNNING;
        } else if (event == CONTROLLER_EVENT_ERROR) {
            next_state = CONTROLLER_STATE_FAULT;
        } else {
            return STEP_STATUS_INVALID_EVENT;
        }
        break;

    case CONTROLLER_STATE_RUNNING:
        if (event == CONTROLLER_EVENT_STOP) {
            next_state = CONTROLLER_STATE_OFF;
        } else if (event == CONTROLLER_EVENT_ERROR) {
            next_state = CONTROLLER_STATE_FAULT;
        } else {
            return STEP_STATUS_INVALID_EVENT;
        }
        break;

    case CONTROLLER_STATE_FAULT:
        if (event != CONTROLLER_EVENT_RESET) {
            return STEP_STATUS_INVALID_EVENT;
        }
        next_state = CONTROLLER_STATE_OFF;
        break;

    default:
        return STEP_STATUS_INVALID_STATE;
    }

    controller->state = next_state;
    return STEP_STATUS_OK;
}

int main(void)
{
    struct controller controller = {
        .state = CONTROLLER_STATE_OFF
    };

    if (controller_step(
            &controller,
            CONTROLLER_EVENT_START,
            false) != STEP_STATUS_OK) {
        return 1;
    }

    if (controller.state != CONTROLLER_STATE_STARTING) {
        return 2;
    }

    if (controller_step(
            &controller,
            CONTROLLER_EVENT_READY,
            false) != STEP_STATUS_OK) {
        return 3;
    }

    if (controller.state != CONTROLLER_STATE_RUNNING) {
        return 4;
    }

    if (controller_step(
            &controller,
            CONTROLLER_EVENT_ERROR,
            false) != STEP_STATUS_OK) {
        return 5;
    }

    if (controller.state != CONTROLLER_STATE_FAULT) {
        return 6;
    }

    return 0;
}
