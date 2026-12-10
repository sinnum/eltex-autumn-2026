#ifndef CLIENTS_H
#define CLIENTS_H

#include <netinet/in.h>
#include <stdint.h>
#include <stddef.h>

typedef struct client_entry {
    struct in_addr ip;
    uint16_t port;
    uint32_t counter;
    struct client_entry *next;
} client_entry_t;

typedef struct {
    client_entry_t **buckets;
    size_t bucket_count;
} client_table_t;

int clients_init(client_table_t *table, size_t bucket_count);
uint32_t clients_next_sequence(client_table_t *table,
                               struct in_addr ip, uint16_t port);
void clients_remove(client_table_t *table,
                    struct in_addr ip, uint16_t port);
void clients_destroy(client_table_t *table);

#endif
