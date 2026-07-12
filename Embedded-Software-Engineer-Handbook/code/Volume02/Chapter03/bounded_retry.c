#include <stddef.h>
#include <stdint.h>

enum poll_result {
    POLL_RESULT_BUSY = 0,
    POLL_RESULT_READY,
    POLL_RESULT_PERMANENT_ERROR
};

enum wait_status {
    WAIT_STATUS_OK = 0,
    WAIT_STATUS_INVALID_ARGUMENT,
    WAIT_STATUS_TIMEOUT,
    WAIT_STATUS_RETRY_LIMIT,
    WAIT_STATUS_DEVICE_ERROR
};

struct scripted_device {
    const enum poll_result *responses;
    size_t response_count;
    size_t next_response;
    uint32_t now_ticks;
};

static enum poll_result poll_device(struct scripted_device *device)
{
    enum poll_result result = POLL_RESULT_BUSY;

    if (device->next_response < device->response_count) {
        result = device->responses[device->next_response];
        ++device->next_response;
    }

    ++device->now_ticks;
    return result;
}

/*
 * max_attempts is the total number of polls, not the number of retries.
 * Zero max_attempts performs no poll and reports the retry limit.  A zero
 * timeout reports timeout before the first poll when max_attempts is nonzero.
 * The caller guarantees that the observed interval cannot hide a full
 * uint32_t counter wrap.
 */
static enum wait_status wait_until_ready(
    struct scripted_device *device,
    uint32_t start_ticks,
    uint32_t timeout_ticks,
    size_t max_attempts,
    size_t *attempts_used)
{
    size_t attempt;

    if ((device == NULL) || (attempts_used == NULL)) {
        return WAIT_STATUS_INVALID_ARGUMENT;
    }

    for (attempt = 0U; attempt < max_attempts; ++attempt) {
        enum poll_result result;

        if ((uint32_t)(device->now_ticks - start_ticks) >= timeout_ticks) {
            *attempts_used = attempt;
            return WAIT_STATUS_TIMEOUT;
        }

        result = poll_device(device);
        if (result == POLL_RESULT_READY) {
            *attempts_used = attempt + 1U;
            return WAIT_STATUS_OK;
        }

        if (result == POLL_RESULT_PERMANENT_ERROR) {
            *attempts_used = attempt + 1U;
            return WAIT_STATUS_DEVICE_ERROR;
        }
    }

    *attempts_used = max_attempts;
    return WAIT_STATUS_RETRY_LIMIT;
}

int main(void)
{
    const enum poll_result ready_script[] = {
        POLL_RESULT_BUSY,
        POLL_RESULT_BUSY,
        POLL_RESULT_READY
    };
    const enum poll_result error_script[] = {
        POLL_RESULT_BUSY,
        POLL_RESULT_PERMANENT_ERROR
    };
    struct scripted_device ready_device = {
        .responses = ready_script,
        .response_count = sizeof(ready_script) / sizeof(ready_script[0]),
        .next_response = 0U,
        .now_ticks = 100U
    };
    struct scripted_device error_device = {
        .responses = error_script,
        .response_count = sizeof(error_script) / sizeof(error_script[0]),
        .next_response = 0U,
        .now_ticks = 200U
    };
    size_t attempts = 0U;

    if (wait_until_ready(&ready_device, 100U, 10U, 4U, &attempts) !=
        WAIT_STATUS_OK) {
        return 1;
    }

    if (attempts != 3U) {
        return 2;
    }

    if (wait_until_ready(&error_device, 200U, 10U, 4U, &attempts) !=
        WAIT_STATUS_DEVICE_ERROR) {
        return 3;
    }

    if (attempts != 2U) {
        return 4;
    }

    return 0;
}
