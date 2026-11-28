
#include "chat.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    if (argc != 2) {
        printf("Использование: %s <имя>\n", argv[0]);
        return 1;
    }

    Chat chat;

    // Инициализация чата
    if (chat_init(&chat, argv[1]) < 0) {
        return 1;
    }

    // Запуск чата
    if (chat_start(&chat) < 0) {
        network_close(&chat.network);
        return 1;
    }

    printf("Введите сообщение или /exit для выхода.\n");
    printf("> ");
    fflush(stdout);

    char input[BUFFER_SIZE];

    // Основной цикл ввода сообщений
    while (fgets(input, sizeof(input), stdin) != NULL) {
        input[strcspn(input, "\n")] = '\0';

        if (strcmp(input, "/exit") == 0) {
            break;
        }

        if (strlen(input) > 0) {
            chat_send_message(&chat, input);
        }

        printf("> ");
        fflush(stdout);
    }

    // Завершение работы
    chat_stop(&chat);

    return 0;
}

