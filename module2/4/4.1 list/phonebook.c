#include "phonebook.h"
#include <stdlib.h>
#include <string.h>

void phonebook_init(phonebook *pb) {
    if (pb == NULL) return;
    pb->head = NULL;
    pb->tail = NULL;
    pb->free_head = NULL; 
    pb->size = 0;
}

void phonebook_free(phonebook *pb) {
    if (pb == NULL) return;
    
    // очищаем активные узлы
    node *current = pb->head;
    while (current != NULL) {
        node *next = current->next;
        free(current);
        current = next;
    }
    
    // очищаем узлы в пуле
    current = pb->free_head;
    while (current != NULL) {
        node *next = current->next;
        free(current);
        current = next;
    }
    
    pb->head = NULL;
    pb->tail = NULL;
    pb->free_head = NULL;
    pb->size = 0;
}

static int compare_contacts(const contact *a, const contact *b) {
    int cmp = strcmp(a->lastname, b->lastname);
    if (cmp != 0) return cmp;
    return strcmp(a->firstname, b->firstname);
}

static void insert_sorted(phonebook *pb, node *new_node) {
    if (pb->head == NULL) {
        pb->head = new_node;
        pb->tail = new_node;
        return;
    }

    node *current = pb->head;
    while (current != NULL && compare_contacts(&new_node->data, &current->data) > 0) {
        current = current->next;
    }

    if (current == NULL) {
        new_node->prev = pb->tail;
        pb->tail->next = new_node;
        pb->tail = new_node;
    } 
    else if (current->prev == NULL) {
        new_node->next = pb->head;
        pb->head->prev = new_node;
        pb->head = new_node;
    } 
    else {
        new_node->next = current;
        new_node->prev = current->prev;
        current->prev->next = new_node;
        current->prev = new_node;
    }
}

int phonebook_add(phonebook *pb, const contact *c) {
    if (pb == NULL || c == NULL) return -1;
    if (strlen(c->firstname) == 0 || strlen(c->lastname) == 0) return -1;

    node *new_node;
    
    // берем узел из пула свободных если он есть
    if (pb->free_head != NULL) {
        new_node = pb->free_head;
        pb->free_head = pb->free_head->next; // сдвигаем вершину стека
    } else {
        // если пул пуст, выделяем новую память
        new_node = (node *)malloc(sizeof(node));
        if (new_node == NULL) return -2;
    }

    new_node->data = *c;
    new_node->next = NULL;
    new_node->prev = NULL; // обязательно обнуляем перед вставкой

    insert_sorted(pb, new_node);
    pb->size++;
    return 0;
}

contact* phonebook_get(phonebook *pb, size_t index) {
    if (pb == NULL || index >= pb->size) return NULL;
    
    node *current = pb->head;
    for (size_t i = 0; i < index; i++) {
        current = current->next;
    }
    return &(current->data);
}

int phonebook_delete(phonebook *pb, size_t index) {
    if (pb == NULL || index >= pb->size) return -3;

    node *current = pb->head;
    for (size_t i = 0; i < index; i++) {
        current = current->next;
    }

    // вырезаем узел из основного списка
    if (current->prev != NULL) {
        current->prev->next = current->next;
    } else {
        pb->head = current->next;
    }

    if (current->next != NULL) {
        current->next->prev = current->prev;
    } else {
        pb->tail = current->prev;
    }

    // кидаем узел в стек свободных 
    current->next = pb->free_head; 
    current->prev = NULL;          
    pb->free_head = current;       

    pb->size--;
    return 0;
}

int phonebook_edit(phonebook *pb, size_t index, const contact *c) {
    if (pb == NULL || index >= pb->size) return -3;
    if (strlen(c->firstname) == 0 || strlen(c->lastname) == 0) return -1;

    phonebook_delete(pb, index);
    return phonebook_add(pb, c); 
}