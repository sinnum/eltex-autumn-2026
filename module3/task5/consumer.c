#include "shm_sync.h"
#include <stdio.h>
#include <stdlib.h>

void run_consumer() {
    shm_header_t *header = NULL;
    
    if (get_shared_memory(&header) == -1) {
        printf("[CONSUMER] No resources found. Is producer running?\n");
        return;
    }

    sem_t *sem_mutex = sem_open(SEM_MUTEX_NAME, 0);
    sem_t *sem_empty = sem_open(SEM_EMPTY_NAME, 0);
    sem_t *sem_full  = sem_open(SEM_FULL_NAME, 0);

    printf("[CONSUMER] Connected to shared memory.\n");

    while (1) {
        P(sem_full);  // Ждем появления блока
        P(sem_mutex); // Захватываем мьютекс

        int offset = header->head_offset;
        block_t *target = NULL;

        while (offset != -1) {
            block_t *b = (block_t *)((char *)header + offset);
            if (b->count > 0) {
                target = b;
                break;
            }
            offset = b->next_offset;
        }

        if (target != NULL) {
            int min = target->data[0];
            int max = target->data[0];
            for (int i = 1; i < target->count; i++) {
                if (target->data[i] < min) min = target->data[i];
                if (target->data[i] > max) max = target->data[i];
            }
            printf("[CONSUMER] Processed block: count=%d, min=%d, max=%d\n", 
                   target->count, min, max);
            
            target->count = 0; // Помечаем как обработанный
            V(sem_mutex);
            V(sem_empty); // Освобождаем слот для производителя
        } else {
            // Если по какой-то причине блока нет (хотя sem_full сработал)
            V(sem_mutex);
        }

        sleep(1); 
    }
    
    // (Сюда код не дойдет из-за while(1))
    sem_close(sem_mutex);
    sem_close(sem_empty);
    sem_close(sem_full);
}