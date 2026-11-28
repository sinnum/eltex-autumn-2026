#include "shm_sync.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

// P-операция (Wait)
void P(sem_t *sem) {
    if (sem_wait(sem) == -1) {
        perror("sem_wait");
        exit(1);
    }
}

// V-операция (Post)
void V(sem_t *sem) {
    if (sem_post(sem) == -1) {
        perror("sem_post");
        exit(1);
    }
}

// Создание и инициализация ресурсов (вызывается Производителем)
int init_shared_memory(shm_header_t **header) {
    // 1. Создаем разделяемую память
    int shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("shm_open");
        exit(1);
    }

    // 2. Задаем размер
    if (ftruncate(shm_fd, SHM_SIZE) == -1) {
        perror("ftruncate");
        exit(1);
    }

    // 3. Отображаем в память процесса
    *header = (shm_header_t *)mmap(NULL, SHM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (*header == MAP_FAILED) {
        perror("mmap");
        exit(1);
    }
    close(shm_fd); // Дескриптор файла больше не нужен после mmap

    // 4. Инициализируем заголовок
    (*header)->head_offset = -1;
    (*header)->tail_offset = -1;
    (*header)->free_offset = sizeof(shm_header_t);

    // 5. Инициализируем семафоры
    sem_t *mutex = sem_open(SEM_MUTEX_NAME, O_CREAT, 0666, 1);
    sem_t *empty = sem_open(SEM_EMPTY_NAME, O_CREAT, 0666, NUM_BLOCKS);
    sem_t *full = sem_open(SEM_FULL_NAME, O_CREAT, 0666, 0);
    
    if (mutex == SEM_FAILED || empty == SEM_FAILED || full == SEM_FAILED) {
        perror("sem_open");
        exit(1);
    }
    
    sem_close(mutex); sem_close(empty); sem_close(full);
    return 0;
}

// Подключение к существующим ресурсам (вызывается Потребителем)
int get_shared_memory(shm_header_t **header) {
    int shm_fd = shm_open(SHM_NAME, O_RDWR, 0666);
    if (shm_fd == -1) return -1; // Память еще не создана

    *header = (shm_header_t *)mmap(NULL, SHM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (*header == MAP_FAILED) {
        perror("mmap");
        exit(1);
    }
    close(shm_fd);
    return 0;
}

// Удаление ресурсов
void destroy_resources(shm_header_t *header) {
    munmap(header, SHM_SIZE);       // Отключаем память
    shm_unlink(SHM_NAME);           // Удаляем объект памяти
    
    sem_unlink(SEM_MUTEX_NAME);     // Удаляем семафоры
    sem_unlink(SEM_EMPTY_NAME);
    sem_unlink(SEM_FULL_NAME);
}