#include <stddef.h>
#include <stdint.h>

struct packet_metadata {
    uint8_t kind;
    uint32_t sequence;
    uint16_t payload_length;
};

_Static_assert(offsetof(struct packet_metadata, kind) == 0U,
               "the first member starts at the structure address");
_Static_assert(offsetof(struct packet_metadata, sequence) >
                   offsetof(struct packet_metadata, kind),
               "members retain declaration order");
_Static_assert(offsetof(struct packet_metadata, payload_length) >
                   offsetof(struct packet_metadata, sequence),
               "members retain declaration order");
_Static_assert(sizeof(struct packet_metadata) >=
                   (sizeof(uint8_t) + sizeof(uint32_t) + sizeof(uint16_t)),
               "structure size includes all members");

int main(void)
{
    const struct packet_metadata metadata = {
        .kind = UINT8_C(1),
        .sequence = UINT32_C(42),
        .payload_length = UINT16_C(8)
    };

    return (metadata.payload_length == UINT16_C(8)) ? 0 : 1;
}
