#include <stddef.h>

int main(void)
{
    const char *const literal_view = "mode";
    char modifiable_copy[] = "mode";

    modifiable_copy[0] = 'M';

    if (sizeof(modifiable_copy) != 5U) {
        return 1;
    }

    if ((modifiable_copy[0] != 'M') ||
        (modifiable_copy[4] != '\0')) {
        return 2;
    }

    if ((literal_view[0] != 'm') || (literal_view[4] != '\0')) {
        return 3;
    }

    return 0;
}
