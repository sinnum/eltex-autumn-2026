#ifndef RAW_UDP_H
#define RAW_UDP_H

#include <stddef.h>
#include <stdint.h>
#include <netinet/in.h>

#define RAW_UDP_MAX_PAYLOAD 2048

typedef struct {
    struct in_addr src_addr;
    struct in_addr dst_addr;
    uint16_t src_port; 
    uint16_t dst_port; 
    size_t payload_len;
    unsigned char payload[RAW_UDP_MAX_PAYLOAD];
} raw_udp_packet_t;

int raw_udp_open(const char *local_ip);
int raw_udp_send(int fd,
                 struct in_addr src_ip,
                 struct in_addr dst_ip,
                 uint16_t src_port,
                 uint16_t dst_port,
                 const void *payload,
                 size_t payload_len);
int raw_udp_receive(int fd, raw_udp_packet_t *packet);
uint16_t raw_udp_checksum(struct in_addr src_ip,
                          struct in_addr dst_ip,
                          const void *udp_segment,
                          size_t udp_len);

#endif
