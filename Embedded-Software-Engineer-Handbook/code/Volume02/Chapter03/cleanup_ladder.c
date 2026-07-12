#include <stdbool.h>
#include <stddef.h>

enum transaction_status {
    TRANSACTION_STATUS_OK = 0,
    TRANSACTION_STATUS_INVALID_ARGUMENT,
    TRANSACTION_STATUS_CLOCK_ERROR,
    TRANSACTION_STATUS_BUS_ERROR,
    TRANSACTION_STATUS_TRANSFER_ERROR
};

struct session {
    bool clock_enabled;
    bool bus_locked;
};

static bool enable_clock(struct session *session, bool fail)
{
    if (fail) {
        return false;
    }

    session->clock_enabled = true;
    return true;
}

static void disable_clock(struct session *session)
{
    session->clock_enabled = false;
}

static bool lock_bus(struct session *session, bool fail)
{
    if (fail) {
        return false;
    }

    session->bus_locked = true;
    return true;
}

static void unlock_bus(struct session *session)
{
    session->bus_locked = false;
}

static enum transaction_status run_transaction(
    struct session *session,
    bool fail_clock,
    bool fail_bus,
    bool fail_transfer)
{
    enum transaction_status status = TRANSACTION_STATUS_OK;

    if (session == NULL) {
        return TRANSACTION_STATUS_INVALID_ARGUMENT;
    }

    if (!enable_clock(session, fail_clock)) {
        return TRANSACTION_STATUS_CLOCK_ERROR;
    }

    if (!lock_bus(session, fail_bus)) {
        status = TRANSACTION_STATUS_BUS_ERROR;
        goto cleanup_clock;
    }

    if (fail_transfer) {
        status = TRANSACTION_STATUS_TRANSFER_ERROR;
        goto cleanup_bus;
    }

cleanup_bus:
    unlock_bus(session);
cleanup_clock:
    disable_clock(session);
    return status;
}

int main(void)
{
    struct session session = {
        .clock_enabled = false,
        .bus_locked = false
    };

    if (run_transaction(&session, false, false, false) !=
        TRANSACTION_STATUS_OK) {
        return 1;
    }

    if (session.clock_enabled || session.bus_locked) {
        return 2;
    }

    if (run_transaction(&session, false, false, true) !=
        TRANSACTION_STATUS_TRANSFER_ERROR) {
        return 3;
    }

    if (session.clock_enabled || session.bus_locked) {
        return 4;
    }

    if (run_transaction(&session, false, true, false) !=
        TRANSACTION_STATUS_BUS_ERROR) {
        return 5;
    }

    if (session.clock_enabled || session.bus_locked) {
        return 6;
    }

    return 0;
}
