#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include "protocol.h"

#define MAX_CLIENTS 30

// вспомогательная функция для точного чтения/записи
int recv_all(int sock, void *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = recv(sock, (char*)buf + total, len - total, 0);
        if (n <= 0) return n;
        total += n;
    }
    return total;
}

int send_all(int sock, const void *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = send(sock, (const char*)buf + total, len - total, 0);
        if (n <= 0) return n;
        total += n;
    }
    return total;
}

int main() {
    int server_fd, new_sock, client_sockets[MAX_CLIENTS];
    struct sockaddr_in address;
    fd_set readfds;
    int max_sd, activity, i, valread;
    char buffer[MAX_PAYLOAD];

    for (i = 0; i < MAX_CLIENTS; i++) client_sockets[i] = 0;

    // создаем TCP сокет
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr *)&address, sizeof(address));
    listen(server_fd, 5);
    printf("[SERVER] Слушаю порт %d...\n", PORT);

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(server_fd, &readfds);
        max_sd = server_fd;

        // добавляем всех клиентов в набор
        for (i = 0; i < MAX_CLIENTS; i++) {
            if (client_sockets[i] > 0) FD_SET(client_sockets[i], &readfds);
            if (client_sockets[i] > max_sd) max_sd = client_sockets[i];
        }

        // ждем активности (select)
        activity = select(max_sd + 1, &readfds, NULL, NULL, NULL);

        // новое подключение
        if (FD_ISSET(server_fd, &readfds)) {
            new_sock = accept(server_fd, NULL, NULL);
            for (i = 0; i < MAX_CLIENTS; i++) {
                if (client_sockets[i] == 0) {
                    client_sockets[i] = new_sock;
                    printf("[SERVER] Новый клиент подключен (сокет %d)\n", new_sock);
                    break;
                }
            }
        }

        // активность существующих клиентов
        for (i = 0; i < MAX_CLIENTS; i++) {
            int sd = client_sockets[i];
            if (sd > 0 && FD_ISSET(sd, &readfds)) {
                Packet pkt;
                if (recv_all(sd, &pkt, sizeof(Packet)) <= 0) {
                    // клиент отключился
                    close(sd);
                    client_sockets[i] = 0;
                    printf("[SERVER] Клиент отключен (сокет %d)\n", sd);
                } else {
                    // читаем payload
                    if (pkt.payload_len <= MAX_PAYLOAD) {
                        if (pkt.payload_len > 0) {
                        recv_all(sd, buffer, pkt.payload_len);
                        }

                        // рассылаем всем остальным
                        for (int j = 0; j < MAX_CLIENTS; j++) {
                        if (client_sockets[j] > 0 && client_sockets[j] != sd) {
                            send_all(client_sockets[j], &pkt, sizeof(Packet));
                            if (pkt.payload_len > 0) {
                                send_all(client_sockets[j], buffer, pkt.payload_len);
                            }
                        }
                        }
                        if (pkt.payload_len > 0) printf("[SERVER] Переслал пакет от %s\n", pkt.username);
                    }
                }
            }
        }
    }
    return 0;
}