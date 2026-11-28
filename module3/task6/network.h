
#ifndef NETWORK_H
#define NETWORK_H

#include <stddef.h>
#include <sys/types.h>
#include <netinet/in.h>

#define CHAT_PORT 8888
#define BROADCAST_IP "192.168.50.255"
#define BUFFER_SIZE 1024

typedef struct {
    int socket_fd;
    struct sockaddr_in broadcast_addr;
} Network;

int network_init(Network *network);

int network_send(Network *network, const char *message);

ssize_t network_receive(Network *network, char *buffer, size_t size);

void network_close(Network *network);

#endif

