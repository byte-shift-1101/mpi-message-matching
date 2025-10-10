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


void insertST(EntryST **table_st, int source, int tag, void *value);
void deleteST(EntryST **table_st, int source, int tag);
void insertS(EntryS **table_s, int source, void *value);
void deleteS(EntryS **table_s, int source);
void insertT(EntryT **table_t, int tag, void *value);
void deleteT(EntryT **table_t, int tag);

EntryST* lookup_ST_entry(EntryST **table_st, int source, int tag);
EntryS* lookup_S_entry(EntryS **table_s, int source);
EntryT* lookup_T_entry(EntryT **table_t, int tag);