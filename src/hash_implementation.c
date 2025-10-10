#include "../include/hash_implementation.h"

#define TABLE_SIZE 65536

// -----------------------------
// Hash functions
// -----------------------------
static inline uint32_t hash_source_tag(int source, int tag) {
    uint32_t a = (uint32_t)source;
    uint32_t b = (uint32_t)tag;
    a = ((a >> 16) ^ a) * 0x45d9f3b;
    b = ((b >> 16) ^ b) * 0x45d9f3b;
    return a ^ (b << 1);
}

static inline uint32_t hash_int(int x) {
    uint32_t y = (uint32_t)x;
    y = ((y >> 16) ^ y) * 0x45d9f3b;
    return y;
}


// -----------------------------
// (source, tag) Hash Table
// -----------------------------
void insert_st(EntryST **table_st, int source, int tag, void *value) {
    uint32_t idx = hash_source_tag(source, tag) % TABLE_SIZE;
    EntryST *new_entry = malloc(sizeof(EntryST));
    new_entry->source = source;
    new_entry->tag = tag;
    new_entry->value = value;
    new_entry->next = NULL;

    if (!table_st[idx]) {
        table_st[idx] = new_entry;
    } else {
        EntryST *curr = table_st[idx];
        while (curr->next) curr = curr->next;
        curr->next = new_entry;
    }
}

// NEW lookup function
EntryST* lookup_st_entry(EntryST **table_st, int source, int tag) {
    uint32_t idx = hash_source_tag(source, tag) % TABLE_SIZE;
    EntryST *curr = table_st[idx];
    while (curr) {
        if (curr->source == source && curr->tag == tag)
            return curr; // Return the whole entry
        curr = curr->next;
    }
    return NULL;
}

void delete_st(EntryST **table_st, int source, int tag) {
    uint32_t idx = hash_source_tag(source, tag) % TABLE_SIZE;
    EntryST **curr = &table_st[idx];
    while (*curr) {
        if ((*curr)->source == source && (*curr)->tag == tag) {
            EntryST *tmp = *curr;
            *curr = (*curr)->next;
            free(tmp);
            return;
        }
        curr = &(*curr)->next;
    }
}

// -----------------------------
// source-only Hash Table
// -----------------------------
void insert_s(EntryS **table_s, int source, void *value) {
    uint32_t idx = hash_int(source) % TABLE_SIZE;
    EntryS *new_entry = malloc(sizeof(EntryS));
    new_entry->source = source;
    new_entry->value = value;
    new_entry->next = NULL;

    if (!table_s[idx]) {
        table_s[idx] = new_entry;
    } else {
        EntryS *curr = table_s[idx];
        while (curr->next) curr = curr->next;
        curr->next = new_entry;
    }
}

EntryS* lookup_s_entry(EntryS **table_s, int source) {
    uint32_t idx = hash_int(source) % TABLE_SIZE;
    EntryS *curr = table_s[idx];
    while (curr) {
        if (curr->source == source)
            return curr; // Return the whole entry
        curr = curr->next;
    }
    return NULL;
}

void delete_s(EntryS **table_s, int source) {
    uint32_t idx = hash_int(source) % TABLE_SIZE;
    EntryS **curr = &table_s[idx];
    while (*curr) {
        if ((*curr)->source == source) {
            EntryS *tmp = *curr;
            *curr = (*curr)->next;
            free(tmp);
            return;
        }
        curr = &(*curr)->next;
    }
}

// -----------------------------
// tag-only Hash Table
// -----------------------------
void insert_t(EntryT **table_t, int tag, void *value) {
    uint32_t idx = hash_int(tag) % TABLE_SIZE;
    EntryT *new_entry = malloc(sizeof(EntryT));
    new_entry->tag = tag;
    new_entry->value = value;
    new_entry->next = NULL;

    if (!table_t[idx]) {
        table_t[idx] = new_entry;
    } else {
        EntryT *curr = table_t[idx];
        while (curr->next) curr = curr->next;
        curr->next = new_entry;
    }
}
EntryT* lookup_t_entry(EntryT **table_t, int tag) {
    uint32_t idx = hash_int(tag) % TABLE_SIZE;
    EntryT *curr = table_t[idx];
    while (curr) {
        if (curr->tag == tag)
            return curr; // Return the whole entry
        curr = curr->next;
    }
    return NULL;
}
void delete_t(EntryT **table_t, int tag) {
    uint32_t idx = hash_int(tag) % TABLE_SIZE;
    EntryT **curr = &table_t[idx];
    while (*curr) {
        if ((*curr)->tag == tag) {
            EntryT *tmp = *curr;
            *curr = (*curr)->next;
            free(tmp);
            return;
        }
        curr = &(*curr)->next;
    }
}
