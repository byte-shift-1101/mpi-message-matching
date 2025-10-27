#include "../include/components.h"
#include "../include/thread_pool.h"

unsigned int hashFunction(int source, int tag) {
    unsigned int a = (unsigned int)source;
    unsigned int b = (unsigned int)tag;
    a = ((a >> 16) ^ a) * 0x45d9f3b;
    b = ((b >> 16) ^ b) * 0x45d9f3b;
    unsigned int h = a ^ (b << 1);
    return h;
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
    unsigned int raw = hashFunction(receive->source, receive->tag);
    int listIndex = (int)(raw % (unsigned int)HASH_TABLE_SIZE);
    R_LL_insert(&table->list[listIndex], receive);
}

R_Node* R_HT_find(R_HashTable *table, int source, int tag) {
    if (table == NULL) return NULL;
    unsigned int raw = hashFunction(source, tag);
    int listIndex = (int)(raw % (unsigned int)HASH_TABLE_SIZE);
    return R_LL_find(&table->list[listIndex], source, tag);
}

R_Node* R_HT_find_using_hash(R_HashTable *table, unsigned int hash) {
    if (table == NULL) return NULL;
    int listIndex = (int)(hash % (unsigned int)HASH_TABLE_SIZE);
    return R_LL_find_using_hash(&table->list[listIndex], hash);
}

void R_HT_delete(R_HashTable *table, int source, int tag) {
    if (table == NULL) return;
    
    R_Node *requiredReceive = R_HT_find(table, source, tag);
    if (requiredReceive == NULL) {
        /* Not found: warn and return quietly to avoid aborting the whole run.
           This can happen in races where a receive was already consumed by another
           thread; treat as no-op. */
        fprintf(stderr, "Warning: Couldn't find posted receive for source=%d tag=%d (already consumed?)\n", source, tag);
        return;
    }
    unsigned int raw = hashFunction(source, tag);
    int listIndex = (int)(raw % (unsigned int)HASH_TABLE_SIZE);
    R_LL_delete(&table->list[listIndex], requiredReceive->receive);
}

void R_HT_delete_using_hash(R_HashTable *table, unsigned int hash) {
    if (table == NULL) return;

    R_Node *requiredReceive = R_HT_find_using_hash(table, hash);
    if (requiredReceive == NULL) {
        /* Not found: warn and return quietly to avoid aborting the whole run.
           This can happen in races where a receive was already consumed by another
           thread; treat as no-op. */
        fprintf(stderr, "Warning: Couldn't find posted receive (already consumed?)\n");
        return;
    }
    int listIndex = (int)(hash % (unsigned int)HASH_TABLE_SIZE);
    R_LL_delete(&table->list[listIndex], requiredReceive->receive);
}

void R_HT_display(R_HashTable *table, ThreadPool *pool) {
    if (table == NULL) return;

    pthread_mutex_lock(&pool -> mutex);
    // printf("\n-------\n");
    printf("> Table:\n");
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        R_LL_display(&table -> list[i], pool);
    }
    // printf("-------\n");
    pthread_mutex_unlock(&pool -> mutex);
}