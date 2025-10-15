#include "../include/components.h"

int hashFunction(int source, int tag) {
    unsigned int a = (unsigned int)source;
    unsigned int b = (unsigned int)tag;
    a = ((a >> 16) ^ a) * 0x45d9f3b;
    b = ((b >> 16) ^ b) * 0x45d9f3b;
    return a ^ (b << 1);
}

R_HashTable* R_HT_create() {
    R_HashTable *table = (R_HashTable*) malloc(sizeof(R_HashTable));
    if (table == NULL) {
        fprintf(stderr, "Memory allocation failed for Receive Hash Table\n");
        exit(EXIT_FAILURE);
    }

    R_HT_init(table);
    return table;
}

void R_HT_init(R_HashTable *table) {
    if (table == NULL) return;
    for (int i = 0; i < HASH_TABLE_SIZE; i++) R_LL_init(&table -> list[i]);
}

void R_HT_insert(R_HashTable *table, Receive *receive) {
    if (table == NULL || receive == NULL) return;
    int listIndex = hashFunction(receive -> source, receive -> tag) % HASH_TABLE_SIZE;
    R_LL_insert(&table -> list[listIndex], receive);
}

Receive* R_HT_find(R_HashTable *table, int source, int tag) {
    if (table == NULL) return NULL;
    int listIndex = hashFunction(source, tag) % HASH_TABLE_SIZE;
    return R_LL_find(&table -> list[listIndex], source, tag);
}

void R_HT_delete(R_HashTable *table, int source, int tag) {
    if (table == NULL) return;
    
    Receive *requiredReceive = R_HT_find(table, source, tag);
    if (requiredReceive == NULL) {
        fprintf(stderr, "Couldn't find any posted receive with given source and tag\n");
        exit(EXIT_FAILURE);
    }
    
    int listIndex = hashFunction(source, tag) % HASH_TABLE_SIZE;
    R_LL_delete(&table -> list[listIndex], requiredReceive);
}

void R_HT_display(R_HashTable *table) {
    printf("\n-------\n");
    for (int i = 0; i < HASH_TABLE_SIZE; i++) R_LL_display(&table -> list[i]);
    printf("-------\n");
}