#ifndef QUEUE_H
#define QUEUE_H

#define MAX_MSG_LEN 256

typedef struct message {
    int priority;              
    char data[MAX_MSG_LEN];   
    struct message *next;      
} message_t;

typedef struct {
    message_t *head;          
} priority_queue_t;

void pq_init(priority_queue_t *pq);
void pq_free(priority_queue_t *pq);
void pq_enqueue(priority_queue_t *pq, int priority, const char *data);
message_t* pq_dequeue_highest(priority_queue_t *pq);
message_t* pq_dequeue_specific(priority_queue_t *pq, int priority);
message_t* pq_dequeue_at_least(priority_queue_t *pq, int min_priority);
void pq_print(priority_queue_t *pq);

#endif
