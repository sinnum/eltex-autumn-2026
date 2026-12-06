
#include "parser.h"

#include <string.h>
#include <stdio.h>
#include <arpa/inet.h>
#include <netinet/in.h>

#include <linux/if_ether.h>
#include <linux/ip.h>
#include <linux/udp.h>

int parse_udp_packet(const unsigned char *buffer,
                     size_t size,
                     PacketInfo *packet)
{
    // Проверяем наличие Ethernet-заголовка
    if (size < ETH_HLEN)
        return 0;

    struct ethhdr eth;
    memcpy(&eth, buffer, sizeof(eth));

    // Принимаем только IPv4
    if (ntohs(eth.h_proto) != ETH_P_IP)
        return 0;

    // Извлекаем MAC-адреса
    snprintf(packet->mac_src, sizeof(packet->mac_src),
             "%02X:%02X:%02X:%02X:%02X:%02X",
             eth.h_source[0], eth.h_source[1],
             eth.h_source[2], eth.h_source[3],
             eth.h_source[4], eth.h_source[5]);

    snprintf(packet->mac_dst, sizeof(packet->mac_dst),
             "%02X:%02X:%02X:%02X:%02X:%02X",
             eth.h_dest[0], eth.h_dest[1],
             eth.h_dest[2], eth.h_dest[3],
             eth.h_dest[4], eth.h_dest[5]);

    // Определяем начало IPv4-заголовка
    size_t ip_offset = ETH_HLEN;

    if (size < ip_offset + sizeof(struct iphdr))
        return 0;

    struct iphdr ip;
    memcpy(&ip, buffer + ip_offset, sizeof(ip));

    // Проверяем версию IP
    if (ip.version != 4)
        return 0;

    // Определяем реальную длину IP-заголовка
    size_t ip_header_size = ip.ihl * 4;

    if (ip_header_size < sizeof(struct iphdr))
        return 0;

    if (size < ip_offset + ip_header_size)
        return 0;

    // Нас интересуют только UDP-пакеты
    if (ip.protocol != IPPROTO_UDP)
        return 0;

    // Пропускаем фрагменты, в которых нет начала UDP-заголовка

    if (ntohs(ip.frag_off) & 0x1FFF)
        return 0;
    size_t ip_total_size = ntohs(ip.tot_len);

    if (ip_total_size < ip_header_size + sizeof(struct udphdr))
        return 0;

    if (ip_total_size > size - ip_offset)
        return 0;

    // Извлекаем IP-адреса
    if (inet_ntop(AF_INET, &ip.saddr,
                  packet->ip_src, sizeof(packet->ip_src)) == NULL)
        return 0;

    if (inet_ntop(AF_INET, &ip.daddr,
                  packet->ip_dst, sizeof(packet->ip_dst)) == NULL)
        return 0;

    // Определяем начало UDP-заголовка
    size_t udp_offset = ip_offset + ip_header_size;

    struct udphdr udp;
    memcpy(&udp, buffer + udp_offset, sizeof(udp));

    size_t udp_size = ntohs(udp.len);
    size_t ip_payload_size = ip_total_size - ip_header_size;

    if (udp_size < sizeof(struct udphdr))
        return 0;

    if (udp_size > ip_payload_size)
        return 0;

    // Извлекаем номера портов
    packet->src_port = ntohs(udp.source);
    packet->dst_port = ntohs(udp.dest);

    // Сохраняем указатель на полезную нагрузку
    packet->payload = buffer + udp_offset + sizeof(struct udphdr);
    packet->payload_size = udp_size - sizeof(struct udphdr);

    return 1;
}
