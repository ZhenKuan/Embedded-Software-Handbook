#include <stddef.h>
#include <stdint.h>

#define MATRIX_COLUMNS 4

enum row_status {
    ROW_STATUS_OK = 0,
    ROW_STATUS_INVALID_ARGUMENT,
    ROW_STATUS_OUT_OF_RANGE
};

static enum row_status sum_matrix_row(
    const uint16_t matrix[][MATRIX_COLUMNS],
    size_t row_count,
    size_t row,
    uint32_t *sum)
{
    uint32_t total = 0U;
    size_t column;

    if ((matrix == NULL) || (sum == NULL)) {
        return ROW_STATUS_INVALID_ARGUMENT;
    }

    if (row >= row_count) {
        return ROW_STATUS_OUT_OF_RANGE;
    }

    for (column = 0U; column < (size_t)MATRIX_COLUMNS; ++column) {
        total += (uint32_t)matrix[row][column];
    }

    *sum = total;
    return ROW_STATUS_OK;
}

int main(void)
{
    const uint16_t matrix[][MATRIX_COLUMNS] = {
        {1U, 2U, 3U, 4U},
        {5U, 6U, 7U, 8U},
        {9U, 10U, 11U, 12U}
    };
    const size_t row_count = sizeof(matrix) / sizeof(matrix[0]);
    uint32_t sum = 0U;

    if (sum_matrix_row(matrix, row_count, 1U, &sum) != ROW_STATUS_OK) {
        return 1;
    }

    if (sum != 26U) {
        return 2;
    }

    return 0;
}
