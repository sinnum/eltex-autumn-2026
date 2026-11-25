#ifndef PHONEBOOK_H
#define PHONEBOOK_H

#include <stddef.h>

typedef struct contact {
    char firstname[32];
    char lastname[32];
    char middlename[32];
    char workspace[32];
    char position[32];
    char numbers[3][13];
    char email[32];
    char social_link[32];
    char messenger_link[32];
} contact;

typedef struct tree_node {
    contact data;
    struct tree_node *left;  
    struct tree_node *right;
} tree_node;

typedef struct phonebook {
    tree_node *root;
    size_t size;
    int add_counter;
} phonebook;

void phonebook_init(phonebook *pb);
void phonebook_free(phonebook *pb);
int phonebook_add(phonebook *pb, const contact *c);
int phonebook_edit(phonebook *pb, size_t index, const contact *c);
int phonebook_delete(phonebook *pb, size_t index);
contact* phonebook_get(phonebook *pb, size_t index);
void phonebook_balance(phonebook *pb);
void phonebook_print_tree(phonebook *pb); 
#endif