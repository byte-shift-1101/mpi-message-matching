#ifndef COMPONENTS_H
#define COMPONENTS_H

#include "../include/utils.h"

typedef struct {
    int source, destination, tag;
    double timestamp;
} Message;

typedef struct {
    int source, tag;
    double timestamp;
} Receive;

typedef struct {
    Receive *receive;
    int sequenceID;
    bool *booking;
} ReceiveDescriptor;

typedef struct {
    ReceiveDescriptor *head, *tail;
} RD_LinkedList;

typedef struct {
    RD_LinkedList list[HASH_TABLE_SIZE];
} RD_HashTable;

typedef struct {
    int totalMessages, messagesMatched;
    int totalReceives, receivesMatched;
} Stats;

typedef struct {
    int rank, sequenceCounter;
    RD_HashTable noWildcardTable, sourceWildcardTable, tagWildcardTable;
    RD_LinkedList bothWildcardList;
    Stats stats;
} Process;

#endif