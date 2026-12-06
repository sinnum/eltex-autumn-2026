
#include "filter.h"
#include "parser.h"

#include <string.h>

static int is_chat_message(const unsigned char *data, size_t size)
{
    if (size >= 5 && memcmp(data, "JOIN|", 5) == 0)
        return 1;

    if (size >= 4 && memcmp(data, "MSG|", 4) == 0)
        return 1;

    if (size >= 6 && memcmp(data, "LEAVE|", 6) == 0)
        return 1;

    return 0;
}

int matches_filter(PacketFilter filter,
                   const struct PacketInfo *packet)
{
    if (filter == FILTER_CHAT) {
        if (packet->src_port != 8888 &&
            packet->dst_port != 8888) {
            return 0;
        }

        return is_chat_message(packet->payload,
                               packet->payload_size);
    }

    if (filter == FILTER_DNS) {
        return packet->src_port == 53 ||
               packet->dst_port == 53;
    }

    return 0;
}

const char *filter_name(PacketFilter filter)
{
    switch (filter) {
        case FILTER_CHAT:
            return "UDP-чат (порт 8888)";

        case FILTER_DNS:
            return "DNS (UDP-порт 53)";

        default:
            return "Неизвестный фильтр";
    }
}

const char *filter_filename(PacketFilter filter)
{
    switch (filter) {
        case FILTER_CHAT:
            return "capture_chat.txt";

        case FILTER_DNS:
            return "capture_dns.txt";

        default:
            return "capture.txt";
    }
}
