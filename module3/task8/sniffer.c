
#define _DEFAULT_SOURCE

#include "sniffer.h"
#include "parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include <time.h>

#include <sys/socket.h>
#include <sys/time.h>
#include <net/if.h>
#include <arpa/inet.h>

#include <linux/if_packet.h>
#include <linux/if_ether.h>

// Флаг остановки захвата
static volatile sig_atomic_t stop_capture = 0;

// Обработчик Ctrl+C
static void handle_signal(int signal_number)
{
    (void)signal_number;
    stop_capture = 1;
}

// Одновременный вывод в терминал и файл
static void log_both(FILE *file, const char *format, ...)
{
    va_list args;
    va_start(args, format);

    va_list copy;
    va_copy(copy, args);

    vprintf(format, args);
    vfprintf(file, format, copy);

    va_end(copy);
    va_end(args);

    fflush(stdout);
    fflush(file);
}

// Вычисление времени с начала захвата
static double get_elapsed_time(struct timespec start)
{
    struct timespec now;

    clock_gettime(CLOCK_MONOTONIC, &now);

    return (now.tv_sec - start.tv_sec) +
           (now.tv_nsec - start.tv_nsec) / 1000000000.0;
}

// Попытка получить доменное имя из DNS-запроса
static int get_dns_name(const unsigned char *data,
                        size_t size,
                        char *name,
                        size_t name_size)
{
    if (size < 17 || name_size == 0)
        return 0;

    unsigned int question_count =
        ((unsigned int)data[4] << 8) | data[5];

    if (question_count == 0)
        return 0;

    size_t offset = 12;
    size_t pos = 0;

    while (offset < size) {
        unsigned int label_size = data[offset++];

        // Сжатые DNS-имена здесь не разбираем
        if ((label_size & 0xC0) != 0)
            return 0;

        if (label_size == 0) {
            if (pos == 0)
                return 0;

            name[pos] = '\0';
            return 1;
        }

        if (label_size > 63 ||
            offset + label_size > size)
            return 0;

        if (pos + label_size + 2 >= name_size)
            return 0;

        if (pos > 0)
            name[pos++] = '.';

        for (unsigned int i = 0; i < label_size; i++) {
            unsigned char c = data[offset++];

            if (!isprint(c))
                return 0;

            name[pos++] = (char)c;
        }
    }

    return 0;
}

// Формирование описания полезной нагрузки
static void format_payload(const PacketInfo *packet,
                           PacketFilter filter,
                           char *output,
                           size_t output_size)
{
    if (filter == FILTER_CHAT) {
        size_t pos = 0;

        pos += snprintf(output, output_size, "Сообщение: ");

        size_t limit = packet->payload_size;

        if (limit > 200)
            limit = 200;

        for (size_t i = 0;
             i < limit && pos + 2 < output_size;
             i++) {

            unsigned char c = packet->payload[i];

            output[pos++] =
                (c >= 32 && c != 127) ? (char)c : '.';
        }

        output[pos] = '\0';

        if (packet->payload_size > limit) {
            snprintf(output + pos, output_size - pos, "...");
        }

        return;
    }

    if (filter == FILTER_DNS) {
        char domain[256];

        unsigned int flags = 0;

        if (packet->payload_size >= 4) {
            flags = ((unsigned int)packet->payload[2] << 8) |
                    packet->payload[3];
        }

        const char *type =
            (flags & 0x8000) ? "DNS-ответ" : "DNS-запрос";

        if (get_dns_name(packet->payload,
                         packet->payload_size,
                         domain,
                         sizeof(domain))) {

            snprintf(output, output_size,
                     "%s: %s", type, domain);
        }
        else {
            snprintf(output, output_size,
                     "%s, размер данных: %zu байт",
                     type, packet->payload_size);
        }
    }
}

int run_capture(PacketFilter filter,
                int duration_seconds,
                const char *interface)
{
    char filename[64];

    snprintf(filename, sizeof(filename), "%s",
             filter_filename(filter));

    // Открываем файл для сохранения результатов
    FILE *file = fopen(filename, "w");

    if (file == NULL) {
        perror("Ошибка создания файла");
        return -1;
    }

    // Создаём RAW-сокет
    int sock = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));

    if (sock < 0) {
        perror("Ошибка создания RAW-сокета");
        fclose(file);
        return -1;
    }

    // Получаем индекс сетевого интерфейса
    unsigned int interface_index = if_nametoindex(interface);

    if (interface_index == 0) {
        perror("Ошибка определения интерфейса");
        close(sock);
        fclose(file);
        return -1;
    }

    // Привязываем сокет к интерфейсу
    struct sockaddr_ll address;
    memset(&address, 0, sizeof(address));

    address.sll_family = AF_PACKET;
    address.sll_protocol = htons(ETH_P_ALL);
    address.sll_ifindex = (int)interface_index;

    if (bind(sock, (struct sockaddr *)&address,
             sizeof(address)) < 0) {

        perror("Ошибка привязки сокета");
        close(sock);
        fclose(file);
        return -1;
    }

    // Устанавливаем тайм-аут приёма
    struct timeval timeout;
    timeout.tv_sec = 0;
    timeout.tv_usec = 200000;

    if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
                   &timeout, sizeof(timeout)) < 0) {

        perror("Ошибка установки тайм-аута");
        close(sock);
        fclose(file);
        return -1;
    }

    // Настраиваем обработку Ctrl+C
    struct sigaction action;
    memset(&action, 0, sizeof(action));

    action.sa_handler = handle_signal;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;

    if (sigaction(SIGINT, &action, NULL) < 0) {
        perror("Ошибка настройки сигнала");
        close(sock);
        fclose(file);
        return -1;
    }

    stop_capture = 0;

    log_both(file, "====================================\n");
    log_both(file, "Начало захвата пакетов\n");
    log_both(file, "Интерфейс: %s\n", interface);
    log_both(file, "Фильтр: %s\n", filter_name(filter));

    if (duration_seconds > 0) {
        log_both(file, "Продолжительность: %d секунд\n",
                 duration_seconds);
    }
    else {
        log_both(file, "Продолжительность: до Ctrl+C\n");
    }

    log_both(file, "Результаты сохраняются в %s\n",
             filename);
    log_both(file, "====================================\n\n");

    unsigned char buffer[65536];

    unsigned long packet_count = 0;

    struct timespec start;
    clock_gettime(CLOCK_MONOTONIC, &start);

    // Основной цикл захвата
    while (!stop_capture) {

        double elapsed = get_elapsed_time(start);

        if (duration_seconds > 0 &&
            elapsed >= duration_seconds) {
            break;
        }

        ssize_t received = recvfrom(
            sock,
            buffer,
            sizeof(buffer),
            0,
            NULL,
            NULL
        );

        if (received < 0) {
            if (errno == EINTR ||
                errno == EAGAIN ||
                errno == EWOULDBLOCK) {
                continue;
            }

            perror("Ошибка получения пакета");
            break;
        }

        PacketInfo packet;

        // Разбираем Ethernet, IPv4 и UDP
        if (!parse_udp_packet(buffer,
                              (size_t)received,
                              &packet)) {
            continue;
        }

        // Проверяем выбранный фильтр
        if (!matches_filter(filter, &packet)) {
            continue;
        }

        packet_count++;

        elapsed = get_elapsed_time(start);

        char payload_description[512];

        format_payload(&packet,
                       filter,
                       payload_description,
                       sizeof(payload_description));

        // Выводим информацию о пакете
        log_both(file, "------------------------------------\n");

        log_both(file, "Пакет №%lu\n", packet_count);

        log_both(file, "Время с начала захвата: %.6f сек.\n",
                 elapsed);

        log_both(file, "MAC отправителя: %s\n",
                 packet.mac_src);

        log_both(file, "MAC получателя: %s\n",
                 packet.mac_dst);

        log_both(file, "IP отправителя: %s\n",
                 packet.ip_src);

        log_both(file, "IP получателя: %s\n",
                 packet.ip_dst);

        log_both(file, "UDP-порт отправителя: %u\n",
                 packet.src_port);

        log_both(file, "UDP-порт получателя: %u\n",
                 packet.dst_port);

        log_both(file, "Размер полезной нагрузки: %zu байт\n",
                 packet.payload_size);

        log_both(file, "%s\n", payload_description);
    }

    double total_time = get_elapsed_time(start);

    log_both(file, "\n====================================\n");
    log_both(file, "Захват завершён\n");
    log_both(file, "Всего подходящих пакетов: %lu\n",
             packet_count);
    log_both(file, "Время захвата: %.3f сек.\n",
             total_time);
    log_both(file, "Файл результатов: %s\n", filename);
    log_both(file, "====================================\n");

    close(sock);
    fclose(file);

    return 0;
}
