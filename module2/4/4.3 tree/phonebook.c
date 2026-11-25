#include "phonebook.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define BALANCE_THRESHOLD 5

void phonebook_init(phonebook *pb) {
    if (pb == NULL) return;
    pb->root = NULL;
    pb->size = 0;
    pb->add_counter = 0;
}

static void free_tree(tree_node *node) {
    if (node == NULL) return;
    free_tree(node->left);
    free_tree(node->right);
    free(node);
}

void phonebook_free(phonebook *pb) {
    if (pb == NULL) return;
    free_tree(pb->root);
    pb->root = NULL;
    pb->size = 0;
}

static int compare_contacts(const contact *a, const contact *b) {
    int cmp = strcmp(a->lastname, b->lastname);
    if (cmp != 0) return cmp;
    return strcmp(a->firstname, b->firstname);
}

static tree_node* insert_node(tree_node *root, tree_node *new_node, int *inserted) {
    if (root == NULL) {
        *inserted = 1; 
        return new_node;
    }
    
    int cmp = compare_contacts(&new_node->data, &root->data);
    if (cmp < 0) {
        root->left = insert_node(root->left, new_node, inserted);
    } else if (cmp > 0) {
        root->right = insert_node(root->right, new_node, inserted);
    } else {
        free(new_node);
        *inserted = 0; 
    }
    return root;
}

static void collect_nodes(tree_node *root, tree_node **arr, int *index) {
    if (root == NULL) return;
    collect_nodes(root->left, arr, index);
    arr[(*index)++] = root;
    collect_nodes(root->right, arr, index);
}

// построение сбалансированного дерева из отсортированного массива
static tree_node* build_balanced_tree(tree_node **arr, int start, int end) {
    if (start > end) return NULL;
    
    int mid = (start + end) / 2;
    tree_node *root = arr[mid];
    
    // обнуляем указатели
    root->left = build_balanced_tree(arr, start, mid - 1);
    root->right = build_balanced_tree(arr, mid + 1, end);
    
    return root;
}

// функция балансировки
void phonebook_balance(phonebook *pb) {
    if (pb == NULL || pb->size < 2) return;

    // выделяем массив под все узлы
    tree_node **arr = (tree_node **)malloc(pb->size * sizeof(tree_node *));
    if (arr == NULL) return;

    // собираем узлы
    int index = 0;
    collect_nodes(pb->root, arr, &index);

    // строим заново
    pb->root = build_balanced_tree(arr, 0, pb->size - 1);

    // чистим массив и сбрасываем счетчик
    free(arr);
    pb->add_counter = 0;
    printf("[SYSTEM] Tree balanced!\n");
}

int phonebook_add(phonebook *pb, const contact *c) {
    if (pb == NULL || c == NULL) return -1;
    if (strlen(c->firstname) == 0 || strlen(c->lastname) == 0) return -1;

    tree_node *new_node = (tree_node *)malloc(sizeof(tree_node));
    if (new_node == NULL) return -2;

    new_node->data = *c;
    new_node->left = NULL;
    new_node->right = NULL;

    int inserted = 0;
    pb->root = insert_node(pb->root, new_node, &inserted);

    if (inserted) {
        pb->size++;
        pb->add_counter++;

        // проверяем, не пора ли балансировать
        if (pb->add_counter >= BALANCE_THRESHOLD) {
            phonebook_balance(pb);
        }
    }

    return 0;
}

// поиск элемента по индексу (In-order)
contact* phonebook_get(phonebook *pb, size_t index) {
    if (pb == NULL || index >= pb->size) return NULL;

    tree_node *curr = pb->root;
    size_t count = 0;
    tree_node *result = NULL;

    tree_node **stack = (tree_node **)malloc(pb->size * sizeof(tree_node *));
    int top = 0;
    
    while (curr != NULL || top > 0) {
        while (curr != NULL) {
            stack[top++] = curr;
            curr = curr->left;
        }
        curr = stack[--top];
        
        if (count == index) {
            result = curr;
            break;
        }
        count++;
        curr = curr->right;
    }
    
    free(stack);
    return result ? &(result->data) : NULL;
}

// вспомогательная функция поиска узла по данным
static tree_node* find_min(tree_node* node) {
    tree_node* current = node;
    while (current && current->left != NULL) current = current->left;
    return current;
}

// рекурсивное удаление
static tree_node* delete_node(tree_node *root, const contact *c) {
    if (root == NULL) return root;

    int cmp = compare_contacts(c, &root->data);
    
    if (cmp < 0) {
        root->left = delete_node(root->left, c);
    } else if (cmp > 0) {
        root->right = delete_node(root->right, c);
    } else {
        // случай 1. нет детей или один ребенок
        if (root->left == NULL) {
            tree_node *temp = root->right;
            free(root);
            return temp;
        } else if (root->right == NULL) {
            tree_node *temp = root->left;
            free(root);
            return temp;
        }

        // случай 2. два ребенка
        // ищем минимальный в правом поддереве (он будет преемником)
        tree_node *temp = find_min(root->right);
        root->data = temp->data; // копируем данные преемника в текущий узел
        // удаляем преемника из правого поддерева
        root->right = delete_node(root->right, &temp->data);
    }
    return root;
}

int phonebook_delete(phonebook *pb, size_t index) {
    if (pb == NULL || index >= pb->size) return -3;

    // находим данные элемента по индексу
    contact *target = phonebook_get(pb, index);
    if (target == NULL) return -3;

    // копируем данные
    contact temp = *target;

    // удаляем узел из дерева
    pb->root = delete_node(pb->root, &temp);
    pb->size--;
    return 0;
}

int phonebook_edit(phonebook *pb, size_t index, const contact *c) {
    if (pb == NULL || index >= pb->size) return -3;
    if (strlen(c->firstname) == 0 || strlen(c->lastname) == 0) return -1;
    phonebook_delete(pb, index);
    phonebook_add(pb, c);
    
    return 0;
}

static void print_tree_recursive(tree_node *root, int level) {
    if (root == NULL) return;

    print_tree_recursive(root->right, level + 1);

    for (int i = 0; i < level; i++) {
        printf("    ");
    }
    printf("%s\n", root->data.lastname);

    print_tree_recursive(root->left, level + 1);
}

void phonebook_print_tree(phonebook *pb) {
    if (pb == NULL || pb->root == NULL) {
        printf("Tree is empty.\n");
        return;
    }
    printf("\nTREE STRUCTURE\n");
    print_tree_recursive(pb->root, 0);
    printf("===================================================\n");
}