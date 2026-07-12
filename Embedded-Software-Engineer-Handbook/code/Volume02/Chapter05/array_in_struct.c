#include <stddef.h>
#include <stdint.h>

#define BLOCK_WORDS 4

struct data_block {
    uint16_t words[BLOCK_WORDS];
    size_t used;
};

static struct data_block make_block(void)
{
    const struct data_block block = {
        .words = {10U, 20U, 30U, 40U},
        .used = (size_t)BLOCK_WORDS
    };

    return block;
}

int main(void)
{
    const struct data_block original = make_block();
    struct data_block copy = original;

    copy.words[0] = 99U;
    copy.used = 1U;

    if ((original.words[0] != 10U) ||
        (original.used != (size_t)BLOCK_WORDS)) {
        return 1;
    }

    if ((copy.words[0] != 99U) || (copy.used != 1U)) {
        return 2;
    }

    return 0;
}
