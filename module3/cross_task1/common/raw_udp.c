#define _POSIX_C_SOURCE 200809L

#include "raw_udp.h"

#include <arpa/inet.h>
#include <errno.h>
#include <linux/if_ether.h>
#include <netinet/ip.h>
#include <netinet/udp.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static uint16_t internet_checksum(const void *data, size_t length)
{
    const unsigned char *bytes = (const unsigned char *)data;
    uint32_t sum = 0;

    while (length > 1) {
        sum += ((uint16_t)bytes[0] << 8) | bytes[1];
        bytes += 2;
        length -= 2;
    }

    if (length == 1)
        sum += (uint16_t)bytes[0] << 8;

    while (sum >> 16)
        sum = (sum & 0xffffu) + (sum >> 16);

    return (uint16_t)~sum;
}

uint16_t raw_udp_checksum(struct in_addr src_ip,
                          struct in_addr dst_ip,
                          const void *udp_segment,
                          size_t udp_len)
{
   
    unsigned char buffer[12 + sizeof(struct udphdr) + RAW_UDP_MAX_PAYLOAD];
    size_t total = 12 + udp_len;

    if (udp_len > sizeof(struct udphdr) + RAW_UDP_MAX_PAYLOAD)
        return 0;

    memcpy(buffer, &src_ip.s_addr, 4);
    memcpy(buffer + 4, &dst_ip.s_addr, 4);
    buffer[8] = 0;
    buffer[9] = IPPROTO_UDP;

    uint16_t udp_len_network = htons((uint16_t)udp_len);
    memcpy(buffer + 10, &udp_len_network, 2);
    memcpy(buffer + 12, udp_segment, udp_len);

    uint16_t result = internet_checksum(buffer, total);
    return htons(result == 0 ? 0xffffu : result);
}

int raw_udp_open(const char *local_ip)
{
    int fd = socket(AF_INET, SOCK_RAW, IPPROTO_UDP);
    if (fd < 0) {
        perror("socket(AF_INET, SOCK_RAW, IPPROTO_UDP)");
        return -1;
    }

    int receive_buffer = 1 << 20;
    (void)setsockopt(fd, SOL_SOCKET, SO_RCVBUF,
                     &receive_buffer, sizeof(receive_buffer));

    struct sockaddr_in local;
    memset(&local, 0, sizeof(local));
    local.sin_family = AF_INET;

    if (inet_pton(AF_INET, local_ip, &local.sin_addr) != 1) {
        fprintf(stderr, "Некорректный локальный IPv4-адрес: %s\n", local_ip);
        close(fd);
        return -1;
    }

    if (bind(fd, (struct sockaddr *)&local, sizeof(local)) < 0) {
        perror("bind(raw socket)");
        close(fd);
        return -1;
    }

    return fd;
}

int raw_udp_send(int fd,
                 struct in_addr src_ip,
                 struct in_addr dst_ip,
                 uint16_t src_port,
                 uint16_t dst_port,
                 const void *payload,
                 size_t payload_len)
{
    if (payload_len > RAW_UDP_MAX_PAYLOAD) {
        errno = EMSGSIZE;
        return -1;
    }

    size_t udp_len = sizeof(struct udphdr) + payload_len;
    unsigned char segment[sizeof(struct udphdr) + RAW_UDP_MAX_PAYLOAD];
    memset(segment, 0, sizeof(segment));

    struct udphdr *udp = (struct udphdr *)segment;
    udp->source = htons(src_port);
    udp->dest = htons(dst_port);
    udp->len = htons((uint16_t)udp_len);
    udp->check = 0;

    if (payload_len > 0)
        memcpy(segment + sizeof(struct udphdr), payload, payload_len);

    udp->check = raw_udp_checksum(src_ip, dst_ip, segment, udp_len);

    struct sockaddr_in destination;
    memset(&destination, 0, sizeof(destination));
    destination.sin_family = AF_INET;
    destination.sin_addr = dst_ip;

    ssize_t sent = sendto(fd, segment, udp_len, 0,
                          (struct sockaddr *)&destination,
                          sizeof(destination));
    if (sent < 0)
        return -1;

    if ((size_t)sent != udp_len) {
        errno = EIO;
        return -1;
    }

    return 0;
}

int raw_udp_receive(int fd, raw_udp_packet_t *packet)
{
    unsigned char buffer[65536];

    ssize_t received = recv(fd, buffer, sizeof(buffer), 0);
    if (received < 0)
        return -1;

    if ((size_t)received < sizeof(struct iphdr))
        return 0;

    const struct iphdr *ip = (const struct iphdr *)buffer;

    if (ip->version != 4 || ip->protocol != IPPROTO_UDP)
        return 0;

    size_t ip_header_len = (size_t)ip->ihl * 4;
    if (ip_header_len < sizeof(struct iphdr) ||
        (size_t)received < ip_header_len + sizeof(struct udphdr))
        return 0;

    /* Ignore fragmented IPv4 datagrams: this small lab protocol sends short packets. */
    if (ntohs(ip->frag_off) & (0x2000u | 0x1fffu))
        return 0;

    const struct udphdr *udp =
        (const struct udphdr *)(buffer + ip_header_len);

    size_t udp_len = ntohs(udp->len);
    if (udp_len < sizeof(struct udphdr) ||
        udp_len > (size_t)received - ip_header_len)
        return 0;

    size_t payload_len = udp_len - sizeof(struct udphdr);
    if (payload_len > sizeof(packet->payload))
        return 0;

    packet->src_addr.s_addr = ip->saddr;
    packet->dst_addr.s_addr = ip->daddr;
    packet->src_port = ntohs(udp->source);
    packet->dst_port = ntohs(udp->dest);
    packet->payload_len = payload_len;

    if (payload_len > 0)
        memcpy(packet->payload,
               buffer + ip_header_len + sizeof(struct udphdr),
               payload_len);

    return 1;
}
