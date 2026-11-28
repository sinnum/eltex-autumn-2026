#ifndef SHM_SYNC_H
#define SHM_SYNC_H

#include <semaphore.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#define SHM_SIZE 4096       // размер разделяемой памяти (4 КБ)
#define MAX_NUMS 50         // максимум чисел в одном блоке
#define NUM_BLOCKS 10       // сколько блоков помещается в память

// Имена POSIX объектов (обязательно начинаются со слэша)
#define SHM_NAME "/shm_prod_cons"
#define SEM_MUTEX_NAME "/sem_mutex"
#define SEM_EMPTY_NAME "/sem_empty"
#define SEM_FULL_NAME  "/sem_full"

// Структура блока в разделяемой памяти
typedef struct {
    int count;          // количество элементов (0 = обработан)
    int next_offset;    // смещение следующего блока (0 = конец)
    int data[MAX_NUMS]; 
} block_t;

// Структура-заголовок 
typedef struct {
    int head_offset;    // смещение первого блока (-1 если пусто)
    int tail_offset;    // смещение последнего блока (-1 если пусто)
    int free_offset;    // смещение для записи следующего блока
} shm_header_t;

// Прототипы функций
void P(sem_t *sem);
void V(sem_t *sem);

int init_shared_memory(shm_header_t **header);
int get_shared_memory(shm_header_t **header);
void destroy_resources(shm_header_t *header);

#endif