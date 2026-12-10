#define _POSIX_C_SOURCE 200809L

#include "../common/raw_udp.h"
#include "../common/protocol.h"
#include "clients.h"

#include <arpa/inet.h>
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t stop_requested = 0;

static void handle_signal(int signo)
{
    (void)signo;
    stop_requested = 1;
}

static void write_u32(unsigned char *p, uint32_t value)
{
    value = htonl(value);
    memcpy(p, &value, sizeof(value));
}

static int is_valid_header(const unsigned char *data, size_t length)
{
    if (length < APP_HEADER_SIZE)
        return 0;

    uint32_t magic;
    memcpy(&magic, data, sizeof(magic));
    return ntohl(magic) == APP_MAGIC;
}

static void print_usage(const char *program)
{
    fprintf(stderr, "Использование: %s <IP_сервера> <порт>\n", program);
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    char *end = NULL;
    unsigned long port_value = strtoul(argv[2], &end, 10);
    if (!end || *end != '\0' || port_value == 0 || port_value > 65535) {
        fprintf(stderr, "Некорректный порт: %s\n", argv[2]);
        return EXIT_FAILURE;
    }
    uint16_t server_port = (uint16_t)port_value;

    struct in_addr server_ip;
    if (inet_pton(AF_INET, argv[1], &server_ip) != 1) {
        fprintf(stderr, "Некорректный IPv4-адрес: %s\n", argv[1]);
        return EXIT_FAILURE;
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    int fd = raw_udp_open(argv[1]);
    if (fd < 0)
        return EXIT_FAILURE;

    client_table_t clients;
    if (clients_init(&clients, 257) < 0) {
        perror("clients_init");
        close(fd);
        return EXIT_FAILURE;
    }

    char ip_text[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &server_ip, ip_text, sizeof(ip_text));
    printf("RAW UDP echo-server запущен на %s:%u\n", ip_text, server_port);
    printf("Остановка: Ctrl+C\n");
    fflush(stdout);

    struct pollfd pfd = { .fd = fd, .events = POLLIN };

    while (!stop_requested) {
        int ready = poll(&pfd, 1, 500);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            perror("poll");
            break;
        }
        if (ready == 0)
            continue;

        raw_udp_packet_t packet;
        int result = raw_udp_receive(fd, &packet);
        if (result < 0) {
            if (errno == EINTR)
                continue;
            perror("raw_udp_receive");
            break;
        }
        if (result == 0)
            continue;

        if (packet.dst_addr.s_addr != server_ip.s_addr ||
            packet.dst_port != server_port)
            continue;

        if (!is_valid_header(packet.payload, packet.payload_len))
            continue;

        unsigned char type = packet.payload[4];

        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &packet.src_addr, client_ip, sizeof(client_ip));

        if (type == APP_TYPE_CLOSE) {
            clients_remove(&clients, packet.src_addr, packet.src_port);
            printf("[CLOSE] %s:%u — счётчик сброшен\n",
                   client_ip, packet.src_port);
            fflush(stdout);
            continue;
        }

        if (type != APP_TYPE_DATA)
            continue;

        size_t text_len = packet.payload_len - APP_HEADER_SIZE;
        if (text_len > APP_MAX_TEXT)
            continue;

        uint32_t sequence = clients_next_sequence(
            &clients, packet.src_addr, packet.src_port);
        if (sequence == 0) {
            fprintf(stderr, "Не удалось выделить запись клиента\n");
            continue;
        }

        unsigned char response[APP_REPLY_HEADER_SIZE + APP_MAX_TEXT];
        uint32_t magic = htonl(APP_MAGIC);
        memcpy(response, &magic, sizeof(magic));
        response[4] = APP_TYPE_REPLY;
        write_u32(response + 5, sequence);
        if (text_len > 0)
            memcpy(response + APP_REPLY_HEADER_SIZE,
                   packet.payload + APP_HEADER_SIZE, text_len);

        if (raw_udp_send(fd, server_ip, packet.src_addr,
                         server_port, packet.src_port,
                         response, APP_REPLY_HEADER_SIZE + text_len) < 0) {
            perror("raw_udp_send");
            continue;
        }

        printf("[%s:%u #%u] ",
               client_ip, packet.src_port, sequence);
        if (text_len > 0)
            fwrite(packet.payload + APP_HEADER_SIZE, 1, text_len, stdout);
        putchar('\n');
        fflush(stdout);
    }

    printf("\nЗавершение сервера...\n");
    clients_destroy(&clients);
    close(fd);
    return EXIT_SUCCESS;
}
