
#include <stdio.h>
#include <stdlib.h>

#include "sniffer.h"
#include "filter.h"

int main(int argc, char *argv[])
{
    const char *interface = "enp0s3";

    // Интерфейс можно передать аргументом
    if (argc > 2) {
        printf("Использование: %s [интерфейс]\n", argv[0]);
        return 1;
    }

    if (argc == 2) {
        interface = argv[1];
    }

    int choice;
    int duration;

    printf("          UDP RAW SNIFFER\n");

    printf("Выберите фильтр:\n");
    printf("1. UDP-чат (порт 8888)\n");
    printf("2. DNS (UDP-порт 53)\n");
    printf("Ваш выбор: ");

    if (scanf("%d", &choice) != 1 ||
        (choice != 1 && choice != 2)) {

        printf("Некорректный выбор.\n");
        return 1;
    }

    printf("\nИнтерфейс: %s\n", interface);

    printf("Введите продолжительность захвата в секундах\n");
    printf("(0 - захват до нажатия Ctrl+C): ");

    if (scanf("%d", &duration) != 1 || duration < 0) {
        printf("Некорректная продолжительность.\n");
        return 1;
    }

    PacketFilter filter = (PacketFilter)choice;

    printf("\nЗапуск захвата...\n\n");

    if (run_capture(filter, duration, interface) < 0) {
        return 1;
    }

    return 0;
}
