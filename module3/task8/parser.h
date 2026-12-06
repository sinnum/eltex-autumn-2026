
#ifndef PARSER_H
#define PARSER_H

#include <stddef.h>
#include <stdint.h>
#include <arpa/inet.h>

typedef struct PacketInfo {
    char mac_src[18];
    char mac_dst[18];

    char ip_src[INET_ADDRSTRLEN];
    char ip_dst[INET_ADDRSTRLEN];

    uint16_t src_port;
    uint16_t dst_port;

    const unsigned char *payload;
    size_t payload_size;
} PacketInfo;

int parse_udp_packet(const unsigned char *buffer,
                     size_t size,
                     PacketInfo *packet);

#endif
