
#include "chat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>
#include <stdbool.h>

// Генерация уникального ID клиента
static void generate_client_id(char *id, size_t size)
{
    snprintf(id, size, "%ld-%ld",
             (long)time(NULL),
             (long)getpid());
}

// Обработка полученного пакета
static void process_message(Chat *chat, char *buffer)
{
    char *type = strtok(buffer, "|");
    char *id = strtok(NULL, "|");
    char *username = strtok(NULL, "|");

    if (type == NULL || id == NULL || username == NULL) {
        return;
    }

    // Игнорируем собственные сообщения
    if (strcmp(id, chat->client_id) == 0) {
        return;
    }

    if (strcmp(type, "JOIN") == 0) {
        printf("\r\033[K[SYSTEM] %s подключился к чату\n> ",
               username);
    }
    else if (strcmp(type, "LEAVE") == 0) {
        printf("\r\033[K[SYSTEM] %s покинул чат\n> ",
               username);
    }
    else if (strcmp(type, "MSG") == 0) {
        char *text = strtok(NULL, "");

        if (text != NULL) {
            printf("\r\033[K%s: %s\n> ", username, text);
        }
    }

    fflush(stdout);
}

// Поток приёма сообщений
static void *receive_messages(void *arg)
{
    Chat *chat = (Chat *)arg;
    char buffer[BUFFER_SIZE];

    while (atomic_load(&chat->running)) {
        ssize_t received = network_receive(
            &chat->network,
            buffer,
            sizeof(buffer)
        );

        if (received > 0) {
            process_message(chat, buffer);
        }
        else if (received < 0 &&
                 errno != EAGAIN &&
                 errno != EWOULDBLOCK &&
                 errno != EINTR) {
            perror("Ошибка приёма");
            break;
        }
    }

    return NULL;
}

// Инициализация чата
int chat_init(Chat *chat, const char *username)
{
    memset(chat, 0, sizeof(Chat));

    if (username == NULL || strlen(username) == 0 ||
        strlen(username) >= USERNAME_SIZE ||
        strchr(username, '|') != NULL) {
        fprintf(stderr, "Некорректное имя пользователя\n");
        return -1;
    }

    chat->network.socket_fd = -1;

    strcpy(chat->username, username);

    generate_client_id(chat->client_id,
                       sizeof(chat->client_id));

    atomic_init(&chat->running, false);

    if (network_init(&chat->network) < 0) {
        return -1;
    }

    return 0;
}

// Запуск чата
int chat_start(Chat *chat)
{
    atomic_store(&chat->running, true);

    if (pthread_create(&chat->receive_thread,
                       NULL,
                       receive_messages,
                       chat) != 0) {
        perror("Ошибка создания потока");
        atomic_store(&chat->running, false);
        return -1;
    }

    char message[BUFFER_SIZE];

    snprintf(message, sizeof(message),
             "JOIN|%s|%s",
             chat->client_id,
             chat->username);

    network_send(&chat->network, message);

    printf("Вы подключились к чату как %s\n", chat->username);

    return 0;
}

// Отправка обычного сообщения
void chat_send_message(Chat *chat, const char *text)
{
    if (text == NULL || strlen(text) == 0) {
        return;
    }

    char message[BUFFER_SIZE];

    int length = snprintf(message, sizeof(message),
                          "MSG|%s|%s|%s",
                          chat->client_id,
                          chat->username,
                          text);

    if (length < 0 || (size_t)length >= sizeof(message)) {
        fprintf(stderr, "Сообщение слишком длинное\n");
        return;
    }

    network_send(&chat->network, message);
}

// Остановка чата
void chat_stop(Chat *chat)
{
    char message[BUFFER_SIZE];

    snprintf(message, sizeof(message),
             "LEAVE|%s|%s",
             chat->client_id,
             chat->username);

    network_send(&chat->network, message);

    atomic_store(&chat->running, false);

    pthread_join(chat->receive_thread, NULL);

    network_close(&chat->network);

    printf("\nВы отключились от чата.\n");
}

