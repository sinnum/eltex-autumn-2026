#include "clients.h"

#include <stdlib.h>
#include <string.h>

static size_t hash_key(struct in_addr ip, uint16_t port, size_t bucket_count)
{
    uint32_t x = ntohl(ip.s_addr);
    x ^= (uint32_t)port * 2654435761u;
    x ^= x >> 16;
    return (size_t)(x % bucket_count);
}

int clients_init(client_table_t *table, size_t bucket_count)
{
    if (!table || bucket_count == 0)
        return -1;

    table->buckets = calloc(bucket_count, sizeof(*table->buckets));
    if (!table->buckets)
        return -1;

    table->bucket_count = bucket_count;
    return 0;
}

uint32_t clients_next_sequence(client_table_t *table,
                               struct in_addr ip, uint16_t port)
{
    size_t index = hash_key(ip, port, table->bucket_count);

    for (client_entry_t *entry = table->buckets[index];
         entry != NULL; entry = entry->next) {
        if (entry->ip.s_addr == ip.s_addr && entry->port == port) {
            return ++entry->counter;
        }
    }

    client_entry_t *entry = calloc(1, sizeof(*entry));
    if (!entry)
        return 0;

    entry->ip = ip;
    entry->port = port;
    entry->counter = 1;
    entry->next = table->buckets[index];
    table->buckets[index] = entry;

    return 1;
}

void clients_remove(client_table_t *table,
                    struct in_addr ip, uint16_t port)
{
    if (!table || !table->buckets)
        return;

    size_t index = hash_key(ip, port, table->bucket_count);
    client_entry_t **current = &table->buckets[index];

    while (*current) {
        client_entry_t *entry = *current;
        if (entry->ip.s_addr == ip.s_addr && entry->port == port) {
            *current = entry->next;
            free(entry);
            return;
        }
        current = &entry->next;
    }
}

void clients_destroy(client_table_t *table)
{
    if (!table || !table->buckets)
        return;

    for (size_t i = 0; i < table->bucket_count; ++i) {
        client_entry_t *entry = table->buckets[i];
        while (entry) {
            client_entry_t *next = entry->next;
            free(entry);
            entry = next;
        }
    }

    free(table->buckets);
    table->buckets = NULL;
    table->bucket_count = 0;
}
