#include <stddef.h>

#define STRINGIFY_RAW(token_) #token_
#define STRINGIFY(token_) STRINGIFY_RAW(token_)
#define FIRMWARE_VERSION 17

int main(void)
{
    static const char version[] = STRINGIFY(FIRMWARE_VERSION);

    return ((sizeof(version) == 3U) &&
            (version[0] == '1') &&
            (version[1] == '7')) ? 0 : 1;
}
