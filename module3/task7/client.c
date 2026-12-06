#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <poll.h>
#include "protocol.h"

#define SERVER_IP "192.168.50.1"

// точное чтение/запись (аналогично серверу)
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

void handle_file_send(int sock, const char *username, const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) { printf("Ошибка: не удалось открыть файл %s\n", filename); return; }

    Packet pkt;
    pkt.type = TYPE_FILE;
    strncpy(pkt.username, username, USERNAME_SIZE - 1);
    strncpy(pkt.filename, filename, FILENAME_SIZE - 1);

    char buf[MAX_PAYLOAD];
    size_t bytes_read;
    
    // последний пакет будет с payload_len = 0.
    while ((bytes_read = fread(buf, 1, MAX_PAYLOAD, f)) > 0) {
        pkt.payload_len = bytes_read;
        send_all(sock, &pkt, sizeof(Packet));
        send_all(sock, buf, bytes_read);
    }
    // сигнал конца файла
    pkt.payload_len = 0;
    send_all(sock, &pkt, sizeof(Packet));
    
    fclose(f);
    printf("Файл %s отправлен.\n", filename);
}

int main(int argc, char *argv[]) {
    if (argc != 2) { printf("Usage: %s <username>\n", argv[0]); return 1; }
    const char *username = argv[1];

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);

    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Ошибка подключения"); return 1;
    }
    printf("Подключено к серверу %s. Введите текст или /file <имя_файла>\n", SERVER_IP);

    struct pollfd fds[2];
    fds[0].fd = STDIN_FILENO;
    fds[0].events = POLLIN;
    fds[1].fd = sock;
    fds[1].events = POLLIN;

    while (1) {
        int ret = poll(fds, 2, -1);
        if (ret < 0) { perror("poll"); break; }

        // ввод с клавиатуры
        if (fds[0].revents & POLLIN) {
            char input[MAX_PAYLOAD];
            if (fgets(input, sizeof(input), stdin) == NULL) break;
            input[strcspn(input, "\n")] = 0;

            if (strncmp(input, "/file ", 6) == 0) {
                handle_file_send(sock, username, input + 6);
            } else if (strlen(input) > 0) {
                Packet pkt;
                pkt.type = TYPE_MSG;
                strncpy(pkt.username, username, USERNAME_SIZE - 1);
                pkt.payload_len = strlen(input) + 1; // +1 для \0
                send_all(sock, &pkt, sizeof(Packet));
                send_all(sock, input, pkt.payload_len);
            }
        }

        // данные из сети
        if (fds[1].revents & POLLIN) {
            Packet pkt;
            if (recv_all(sock, &pkt, sizeof(Packet)) <= 0) {
                printf("Сервер отключен.\n"); break;
            }

            char buf[MAX_PAYLOAD];
            if (pkt.payload_len > 0) recv_all(sock, buf, pkt.payload_len);
            
            if (pkt.type == TYPE_MSG) {
                printf("\r[%s]: %s\n> ", pkt.username, buf);
            } else if (pkt.type == TYPE_FILE) {
                // сохраняем файл
                char out_name[FILENAME_SIZE + 10];
                snprintf(out_name, sizeof(out_name), "recv_%s", pkt.filename);
                
                if (pkt.payload_len > 0) {
                    // открываем, пишем, закрываем
                    FILE *f = fopen(out_name, "ab"); 
                    if (f) {
                        fwrite(buf, 1, pkt.payload_len, f);
                        fclose(f);
                    }
                } else {
                    // пришел пакет с payload_len == 0 (конец файла)
                    printf("\r[СИСТЕМА] Файл %s успешно получен!\n> ", out_name);
                }
            }
            fflush(stdout);
        }
    }

    close(sock);
    return 0;
}