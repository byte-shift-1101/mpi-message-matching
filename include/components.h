#ifndef COMPONENTS_H
#define COMPONENTS_H

#include "../include/utils.h"

#define WILDCARD -1

// Incoming messages
typedef struct {
    int source, destination, tag;
    double timestamp;
} Message;

Message* create_message(int source, int destination, int tag, double timestamp);
void send_message(Process *process, Message *message);

// Posted receives
typedef struct {
    int rank, source, tag;
    double timestamp;
    int sequenceID;
    bool booking[THREAD_COUNT];
} Receive;

Receive* create_receive(int rank, int source, int tag, double timestamp);

// Linked list and their nodes for posted receives
typedef struct R_Node {
    Receive *receive;
    R_Node *next;
} R_Node;

typedef struct {
    R_Node *head, *tail;
} R_LinkedList;

R_Node* create_R_Node(Receive *receive);
void R_LL_insert(R_LinkedList *linkedList, Receive *receive);
Receive* R_LL_find(R_LinkedList *linkedList, int source, int tag);
void R_LL_delete(R_LinkedList *linkedList, Receive *receive);

// Linked list and their nodes for unexpected messages
typedef struct M_Node {
    Message *message;
    M_Node *next;
} M_Node;

typedef struct {
    M_Node *head, *tail;
} M_LinkedList;

M_Node* create_M_Node(Message *message);
void M_LL_insert(M_LinkedList *linkedList, Message *message);
Message* M_LL_find(M_LinkedList *linkedList, int source, int tag);
void M_LL_delete(M_LinkedList *linkedList, Message *message);

// Hash table containing posted receives
typedef struct {
    R_LinkedList list[HASH_TABLE_SIZE];
} R_HashTable;

static inline int hashFunction(int source, int tag);
void R_HT_insert(R_HashTable *table, Receive *receive);
Receive* R_HT_find(R_HashTable *table, int source, int tag);
void R_HT_delete(R_HashTable *table, int source, int tag);

typedef struct {
    int totalMessages, messagesMatched;
    int totalReceives, receivesMatched;
} Stats;

typedef struct {
    int rank, sequenceCounter;
    R_HashTable noWildcardTable, sourceWildcardTable, tagWildcardTable;
    R_LinkedList bothWildcardList;
    M_LinkedList unexpectedMessages;
    Stats stats;
} Process;


#endif