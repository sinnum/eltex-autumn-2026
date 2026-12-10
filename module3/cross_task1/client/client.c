#define _POSIX_C_SOURCE 200809L

#include "../common/raw_udp.h"
#include "../common/protocol.h"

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

static void print_usage(const char *program)
{
    fprintf(stderr,
        "Использование: %s <локальный_IP> <локальный_порт> "
        "<IP_сервера> <порт_сервера>\n", program);
}

static int parse_port(const char *text, uint16_t *port)
{
    char *end = NULL;
    unsigned long value = strtoul(text, &end, 10);
    if (!end || *end != '\0' || value == 0 || value > 65535)
        return -1;
    *port = (uint16_t)value;
    return 0;
}

static int send_data(int fd, struct in_addr local_ip, uint16_t local_port,
                     struct in_addr server_ip, uint16_t server_port,
                     const char *text, size_t text_len)
{
    unsigned char payload[APP_HEADER_SIZE + APP_MAX_TEXT];
    uint32_t magic = htonl(APP_MAGIC);
    memcpy(payload, &magic, sizeof(magic));
    payload[4] = APP_TYPE_DATA;
    if (text_len > 0)
        memcpy(payload + APP_HEADER_SIZE, text, text_len);

    return raw_udp_send(fd, local_ip, server_ip,
                        local_port, server_port,
                        payload, APP_HEADER_SIZE + text_len);
}

static void send_close_message(int fd, struct in_addr local_ip,
                               uint16_t local_port,
                               struct in_addr server_ip,
                               uint16_t server_port)
{
    unsigned char payload[APP_HEADER_SIZE];
    uint32_t magic = htonl(APP_MAGIC);
    memcpy(payload, &magic, sizeof(magic));
    payload[4] = APP_TYPE_CLOSE;

    if (raw_udp_send(fd, local_ip, server_ip,
                     local_port, server_port,
                     payload, sizeof(payload)) < 0)
        perror("Не удалось отправить CLOSE");
    else
        printf("Отправлено уведомление CLOSE серверу\n");
}

int main(int argc, char **argv)
{
    if (argc != 5) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    uint16_t local_port, server_port;
    if (parse_port(argv[2], &local_port) < 0 ||
        parse_port(argv[4], &server_port) < 0) {
        fprintf(stderr, "Порт должен быть числом от 1 до 65535\n");
        return EXIT_FAILURE;
    }

    struct in_addr local_ip, server_ip;
    if (inet_pton(AF_INET, argv[1], &local_ip) != 1 ||
        inet_pton(AF_INET, argv[3], &server_ip) != 1) {
        fprintf(stderr, "Некорректный IPv4-адрес\n");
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

    char local_text[INET_ADDRSTRLEN], server_text[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &local_ip, local_text, sizeof(local_text));
    inet_ntop(AF_INET, &server_ip, server_text, sizeof(server_text));

    printf("RAW UDP echo-client: %s:%u -> %s:%u\n",
           local_text, local_port, server_text, server_port);
    printf("Введите сообщение и нажмите Enter. Для выхода: /quit\n");

    struct pollfd pfds[2] = {
        { .fd = STDIN_FILENO, .events = POLLIN },
        { .fd = fd, .events = POLLIN }
    };

    char line[APP_MAX_TEXT + 2];

    while (!stop_requested) {
        int ready = poll(pfds, 2, 500);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            perror("poll");
            break;
        }
        if (ready == 0)
            continue;

        if (pfds[0].revents & (POLLIN | POLLHUP)) {
            if (!fgets(line, sizeof(line), stdin)) {
                stop_requested = 1;
                break;
            }

            size_t length = strlen(line);
            while (length > 0 &&
                   (line[length - 1] == '\n' || line[length - 1] == '\r'))
                line[--length] = '\0';

            if (strcmp(line, "/quit") == 0) {
                stop_requested = 1;
                break;
            }

            if (length == 0)
                continue;

            if (length > APP_MAX_TEXT)
                length = APP_MAX_TEXT;

            if (send_data(fd, local_ip, local_port,
                          server_ip, server_port, line, length) < 0)
                perror("send_data");
        }

        if (pfds[1].revents & POLLIN) {
            raw_udp_packet_t packet;
            int result = raw_udp_receive(fd, &packet);
            if (result < 0) {
                if (errno != EINTR)
                    perror("raw_udp_receive");
                continue;
            }
            if (result == 0)
                continue;

            if (packet.src_addr.s_addr != server_ip.s_addr ||
                packet.dst_addr.s_addr != local_ip.s_addr ||
                packet.src_port != server_port ||
                packet.dst_port != local_port)
                continue;

            if (packet.payload_len < APP_REPLY_HEADER_SIZE)
                continue;

            uint32_t magic;
            memcpy(&magic, packet.payload, sizeof(magic));
            if (ntohl(magic) != APP_MAGIC ||
                packet.payload[4] != APP_TYPE_REPLY)
                continue;

            uint32_t sequence;
            memcpy(&sequence, packet.payload + 5, sizeof(sequence));
            sequence = ntohl(sequence);

            size_t text_len = packet.payload_len - APP_REPLY_HEADER_SIZE;
            printf("Ответ сервера (#%u): ", sequence);
            if (text_len > 0)
                fwrite(packet.payload + APP_REPLY_HEADER_SIZE,
                       1, text_len, stdout);
            putchar('\n');
            fflush(stdout);
        }
    }

    send_close_message(fd, local_ip, local_port, server_ip, server_port);
    close(fd);
    printf("Клиент завершён\n");
    return EXIT_SUCCESS;
}
