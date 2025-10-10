#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

typedef struct EntryST {
    int source;
    int tag;
    void *value;
    struct EntryST *next;
} EntryST;

typedef struct EntryS {
    int source;
    void *value;
    struct EntryS *next;
} EntryS;

typedef struct EntryT {
    int tag;
    void *value;
    struct EntryT *next;
} EntryT;

// --- Original Functions ---
void insert_st(EntryST **table_st, int source, int tag, void *value);
void delete_st(EntryST **table_st, int source, int tag);
void insert_s(EntryS **table_s, int source, void *value);
void delete_s(EntryS **table_s, int source);
void insert_t(EntryT **table_t, int tag, void *value);
void delete_t(EntryT **table_t, int tag);

// --- NEW: Functions to get the Entry node itself ---
EntryST* lookup_st_entry(EntryST **table_st, int source, int tag);
EntryS* lookup_s_entry(EntryS **table_s, int source);
EntryT* lookup_t_entry(EntryT **table_t, int tag);