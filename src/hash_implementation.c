#include "../include/components.h"

static inline int hashFunction(int source, int tag) {
    unsigned int a = (unsigned int)source;
    unsigned int b = (unsigned int)tag;
    a = ((a >> 16) ^ a) * 0x45d9f3b;
    b = ((b >> 16) ^ b) * 0x45d9f3b;
    return a ^ (b << 1);
}

void R_HT_insert(R_HashTable *table, Receive *receive) {
    if (table == NULL || receive == NULL) return;
    int listIndex = hashFunction(receive -> source, receive -> tag) % HASH_TABLE_SIZE;
    R_LL_insert(&table -> list[listIndex], receive);
}

Receive* R_HT_find(R_HashTable *table, int source, int tag) {
    if (table == NULL) return;
    int listIndex = hashFunction(source, tag) % HASH_TABLE_SIZE;
    return R_LL_find(&table -> list[listIndex], source, tag);
}

void R_HT_delete(R_HashTable *table, int source, int tag) {
    if (table == NULL) return;
    int listIndex = hashFunction(source, tag) % HASH_TABLE_SIZE;

    Receive *requiredReceive = R_HT_find(&table -> list[listIndex], source, tag);
    if (requiredReceive == NULL) {
        fprintf(stderr, "Couldn't find any posted receive with given source and tag\n");
        exit(EXIT_FAILURE);
    }

    R_LL_delete(&table -> list[listIndex], requiredReceive);
}