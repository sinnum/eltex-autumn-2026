#include "queue.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void pq_init(priority_queue_t *pq) {
    if (pq == NULL) return;
    pq->head = NULL;
}

void pq_free(priority_queue_t *pq) {
    if (pq == NULL) return;
    message_t *current = pq->head;
    while (current != NULL) {
        message_t *next = current->next;
        free(current);
        current = next;
    }
    pq->head = NULL;
}

void pq_enqueue(priority_queue_t *pq, int priority, const char *data) {
    if (pq == NULL || priority < 0 || priority > 255) return;

    // создаем новый узел
    message_t *new_msg = (message_t *)malloc(sizeof(message_t));
    if (new_msg == NULL) {
        perror("malloc");
        return;
    }
    new_msg->priority = priority;
    strncpy(new_msg->data, data, MAX_MSG_LEN - 1);
    new_msg->data[MAX_MSG_LEN - 1] = '\0';
    new_msg->next = NULL;

    // вставляем в нужное место
    // если список пуст или новый приоритет ВЫШЕ текущего первого
    if (pq->head == NULL || pq->head->priority < new_msg->priority) {
        new_msg->next = pq->head;
        pq->head = new_msg;
        return;
    }

    // ищем место для вставки
    message_t *current = pq->head;
    
    // идем по списку, пока следующий элемент существует и его приоритет >= приоритету нового элемента
    while (current->next != NULL && current->next->priority >= new_msg->priority) {
        current = current->next;
    }

    // вставляем после current
    new_msg->next = current->next;
    current->next = new_msg;
}

message_t* pq_dequeue_highest(priority_queue_t *pq) {
    if (pq == NULL || pq->head == NULL) return NULL;
    
    message_t *target = pq->head;
    pq->head = pq->head->next;
    target->next = NULL; // отвязываем от списка
    return target;
}

message_t* pq_dequeue_specific(priority_queue_t *pq, int priority) {
    if (pq == NULL || pq->head == NULL) return NULL;

    message_t *current = pq->head;
    message_t *prev = NULL;

    while (current != NULL) {
        if (current->priority == priority) {
            if (prev == NULL) {
                pq->head = current->next;
            } else {
                prev->next = current->next;
            }
            current->next = NULL;
            return current;
        }
        prev = current;
        current = current->next;
    }
    return NULL; 
}

message_t* pq_dequeue_at_least(priority_queue_t *pq, int min_priority) {
    if (pq == NULL || pq->head == NULL) return NULL;

    // Если даже голова меньше порога — подходящих нет
    if (pq->head->priority < min_priority) return NULL;

    message_t *prev = NULL;
    message_t *current = pq->head;

    // Ищем последний элемент с priority >= min_priority
    message_t *target = NULL;
    message_t *target_prev = NULL;

    while (current != NULL && current->priority >= min_priority) {
        target_prev = prev;
        target = current;
        prev = current;
        current = current->next;
    }

    // Отвязываем target от списка
    if (target_prev == NULL) {
        pq->head = target->next;
    } else {
        target_prev->next = target->next;
    }
    target->next = NULL;
    return target;
}

void pq_print(priority_queue_t *pq) {
    if (pq == NULL || pq->head == NULL) {
        printf("[Queue is empty]\n");
        return;
    }
    printf("Queue state:\n");
    message_t *current = pq->head;
    while (current != NULL) {
        printf("  [P:%d | %s]\n", current->priority, current->data);
        current = current->next;
    }
}
