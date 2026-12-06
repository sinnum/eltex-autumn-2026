
#ifndef SNIFFER_H
#define SNIFFER_H

#include "filter.h"

int run_capture(PacketFilter filter,
                int duration_seconds,
                const char *interface);

#endif
