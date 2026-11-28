#include "shm_sync.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

void run_producer() {
    shm_header_t *header = NULL;
    
    // Пытаемся подключиться. Если не вышло — мы первые, создаем.
    if (get_shared_memory(&header) == -1) {
        init_shared_memory(&header);
        printf("[PRODUCER] Resources initialized.\n");
    } else {
        printf("[PRODUCER] Connected to existing resources.\n");
    }

    // Открываем семафоры для работы
    sem_t *sem_mutex = sem_open(SEM_MUTEX_NAME, 0);
    sem_t *sem_empty = sem_open(SEM_EMPTY_NAME, 0);
    sem_t *sem_full  = sem_open(SEM_FULL_NAME, 0);

    srand(time(NULL) ^ getpid());

    while (1) {
        P(sem_empty); // Ждем свободный слот
        P(sem_mutex); // Захватываем мьютекс

        if (header->free_offset + sizeof(block_t) > SHM_SIZE) {
            V(sem_mutex);
            printf("[PRODUCER] Memory is full. Waiting for consumers...\n");
            V(sem_empty); 
            break; // Память закончилась
        }

        block_t *new_block = (block_t *)((char *)header + header->free_offset);
        new_block->count = rand() % MAX_NUMS + 1;
        new_block->next_offset = -1;

        for (int i = 0; i < new_block->count; i++) {
            new_block->data[i] = rand() % 1000;
        }

        // Вшиваем в связный список
        if (header->head_offset == -1) {
            header->head_offset = header->free_offset;
        } else {
            block_t *prev = (block_t *)((char *)header + header->tail_offset);
            prev->next_offset = header->free_offset;
        }
        header->tail_offset = header->free_offset;
        header->free_offset += sizeof(block_t);

        V(sem_mutex);
        V(sem_full); // Сигнализируем потребителям

        printf("[PRODUCER] Generated block with %d items.\n", new_block->count);
        sleep(rand() % 2 + 1); 
    }

    printf("[PRODUCER] Generation done. Waiting for all blocks to be processed...\n");
    while (1) {
        P(sem_mutex);
        int all_processed = 1;
        int offset = header->head_offset;
        while (offset != -1) {
            block_t *b = (block_t *)((char *)header + offset);
            if (b->count > 0) {
                all_processed = 0;
                break;
            }
            offset = b->next_offset;
        }
        V(sem_mutex);

        if (all_processed) {
            printf("[PRODUCER] All blocks processed. Cleaning up.\n");
            break;
        }
        sleep(2);
    }

    sem_close(sem_mutex);
    sem_close(sem_empty);
    sem_close(sem_full);
    
    destroy_resources(header);
    printf("[PRODUCER] Resources destroyed.\n");
}