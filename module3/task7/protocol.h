#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stddef.h>

#define PORT 8888
#define MAX_PAYLOAD 1024
#define USERNAME_SIZE 32
#define FILENAME_SIZE 64

// типы пакетов
#define TYPE_MSG  1
#define TYPE_FILE 2

// структура пакета (передается по TCP)
typedef struct {
    int type;                     // 1 = текст, 2 = файл
    char username[USERNAME_SIZE]; // кто отправил
    char filename[FILENAME_SIZE]; // имя файла (если type == 2)
    size_t payload_len;           // размер данных
} Packet;

#endif