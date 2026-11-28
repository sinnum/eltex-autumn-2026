
#include "network.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>

int network_init(Network *network)
{
    // Создание UDP-сокета
    network->socket_fd = socket(AF_INET, SOCK_DGRAM, 0);

    if (network->socket_fd < 0) {
        perror("Ошибка создания сокета");
        return -1;
    }

    // Разрешаем широковещательную отправку
    int option = 1;

    if (setsockopt(network->socket_fd, SOL_SOCKET,
                   SO_BROADCAST, &option, sizeof(option)) < 0) {
        perror("Ошибка настройки SO_BROADCAST");
        network_close(network);
        return -1;
    }

    // Разрешаем повторное использование UDP-порта
    if (setsockopt(network->socket_fd, SOL_SOCKET,
                   SO_REUSEADDR, &option, sizeof(option)) < 0) {
        perror("Ошибка настройки SO_REUSEADDR");
        network_close(network);
        return -1;
    }

    // Небольшой тайм-аут приёма для корректного завершения потока
    struct timeval timeout;
    timeout.tv_sec = 0;
    timeout.tv_usec = 200000;

    if (setsockopt(network->socket_fd, SOL_SOCKET,
                   SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("Ошибка настройки тайм-аута");
        network_close(network);
        return -1;
    }

    // Настройка локального адреса и порта
    struct sockaddr_in local_addr;
    memset(&local_addr, 0, sizeof(local_addr));

    local_addr.sin_family = AF_INET;
    local_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    local_addr.sin_port = htons(CHAT_PORT);

    if (bind(network->socket_fd,
             (struct sockaddr *)&local_addr,
             sizeof(local_addr)) < 0) {
        perror("Ошибка привязки сокета");
        network_close(network);
        return -1;
    }

    // Настройка широковещательного адреса назначения
    memset(&network->broadcast_addr, 0,
           sizeof(network->broadcast_addr));

    network->broadcast_addr.sin_family = AF_INET;
    network->broadcast_addr.sin_port = htons(CHAT_PORT);

    if (inet_pton(AF_INET, BROADCAST_IP,
                  &network->broadcast_addr.sin_addr) != 1) {
        fprintf(stderr, "Некорректный broadcast-адрес\n");
        network_close(network);
        return -1;
    }

    return 0;
}

// Отправка сообщения всем участникам сети
int network_send(Network *network, const char *message)
{
    ssize_t sent = sendto(
        network->socket_fd,
        message,
        strlen(message),
        0,
        (struct sockaddr *)&network->broadcast_addr,
        sizeof(network->broadcast_addr)
    );

    if (sent < 0) {
        perror("Ошибка отправки сообщения");
        return -1;
    }

    return 0;
}

// Приём сообщения из сети
ssize_t network_receive(Network *network, char *buffer, size_t size)
{
    ssize_t received = recvfrom(
        network->socket_fd,
        buffer,
        size - 1,
        0,
        NULL,
        NULL
    );

    if (received >= 0) {
        buffer[received] = '\0';
    }

    return received;
}

// Закрытие сокета
void network_close(Network *network)
{
    if (network->socket_fd >= 0) {
        close(network->socket_fd);
        network->socket_fd = -1;
    }
}

