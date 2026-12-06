
#ifndef FILTER_H
#define FILTER_H

#include <stddef.h>

typedef enum {
    FILTER_CHAT = 1,
    FILTER_DNS = 2
} PacketFilter;

struct PacketInfo;

int matches_filter(PacketFilter filter,
                   const struct PacketInfo *packet);

const char *filter_name(PacketFilter filter);

const char *filter_filename(PacketFilter filter);

#endif
