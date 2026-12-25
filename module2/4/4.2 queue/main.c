#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "queue.h"
#include <time.h>

void clear_input() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void menu() {
    printf("\nqueue\n");
    printf("1) Показать очередь\n");
    printf("2) Добавить элемент\n");
    printf("3) Извлечь первый в очереди\n");
    printf("4) Извлечь элемент с приоритетом\n");
    printf("5) Извлечь элемент с приоритетом не ниже\n");
    printf("6) 10 сообщений\n");
    printf("0) Выход\n");
    printf("Выбор: ");
}

// красивый вывод
void print_extracted(message_t *msg) {
    if (msg != NULL) {
        printf("--> Извлечено: [P:%d] %s\n", msg->priority, msg->data);
        free(msg);
    } else {
        printf("--> Элемент не найден (или очередь пуста).\n");
    }
}

int main() {
    srand(time(NULL)); 

    priority_queue_t pq;
    pq_init(&pq);

    int choice;
    
    while (1) {
        menu();
        
        // читаем выбор пользователя
        if (scanf("%d", &choice) != 1) {
            printf("Ошибка ввода. Введите число.\n");
            clear_input();
            continue;
        }
        clear_input();
        
        switch (choice) {
            case 0:
                printf("Очистка памяти и выход...\n");
                pq_free(&pq);
                return 0;
                
            case 1:
                pq_print(&pq);
                break;
                
            case 2: {
                int priority;
                char data[MAX_MSG_LEN];
                
                printf("Введите приоритет (0-255): ");
                if (scanf("%d", &priority) != 1) {
                    printf("Ошибка ввода приоритета.\n");
                    clear_input();
                    break;
                }
                clear_input();
                
                if (priority < 0 || priority > 255) {
                    printf("Ошибка: приоритет должен быть от 0 до 255.\n");
                    break;
                }
                
                printf("Введите текст сообщения: ");
                if (fgets(data, sizeof(data), stdin) != NULL) {
                    data[strcspn(data, "\n")] = 0; 
                }
                
                pq_enqueue(&pq, priority, data);
                printf("Элемент добавлен.\n");
                break;
            }
                
            case 3: {
                message_t *msg = pq_dequeue_highest(&pq);
                print_extracted(msg);
                break;
            }
                
            case 4: {
                int priority;
                printf("Введите приоритет для извлечения: ");
                if (scanf("%d", &priority) != 1) {
                    printf("Ошибка ввода.\n");
                    clear_input();
                    break;
                }
                clear_input();
                
                message_t *msg = pq_dequeue_specific(&pq, priority);
                print_extracted(msg);
                break;
            }
                
            case 5: {
                int min_priority;
                printf("Введите минимальный приоритет: ");
                if (scanf("%d", &min_priority) != 1) {
                    printf("Ошибка ввода.\n");
                    clear_input();
                    break;
                }
                clear_input();
                
                message_t *msg = pq_dequeue_at_least(&pq, min_priority);
                print_extracted(msg);
                break;
            }
            case 6: {
                printf("Генерация 10 случайных сообщений\n");
                for (int i = 0; i < 10; i++) {
                    // генерируем случайный приоритет от 0 до 255
                    int rand_prio = rand() % 256; 
                    
                    // генерируем текст сообщения
                    char rand_text[50];
                    sprintf(rand_text, "Auto msg #%d", i + 1);
                    
                    // добавляем в очередь
                    pq_enqueue(&pq, rand_prio, rand_text);
                    printf("  + Добавлено: [P:%d] %s\n", rand_prio, rand_text);
                }
                printf("Готово! Нажмите 1, чтобы увидеть, как они отсортировались.\n");
                break;
            }
                
            default:
                printf("Неверный пункт меню.\n");
                break;
        }
    }
    
    return 0;
}
