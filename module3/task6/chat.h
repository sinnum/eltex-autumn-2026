
#ifndef CHAT_H
#define CHAT_H

#include "network.h"

#include <pthread.h>
#include <stdatomic.h>

#define USERNAME_SIZE 32
#define CLIENT_ID_SIZE 37

typedef struct {
    Network network;
    char username[USERNAME_SIZE];
    char client_id[CLIENT_ID_SIZE];
    atomic_bool running;
    pthread_t receive_thread;
} Chat;

int chat_init(Chat *chat, const char *username);

int chat_start(Chat *chat);

void chat_send_message(Chat *chat, const char *message);

void chat_stop(Chat *chat);

#endif

