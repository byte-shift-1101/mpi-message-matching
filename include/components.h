#ifndef COMPONENTS_H
#define COMPONENTS_H

#include "../include/utils.h"

#define WILDCARD -1

typedef struct Message Message;
typedef struct Receive Receive;
typedef struct R_Node R_Node;
typedef struct R_LinkedList R_LinkedList;
typedef struct R_HashTable R_HashTable;
typedef struct M_Node M_Node;
typedef struct M_LinkedList M_LinkedList;
typedef struct Process Process;

// Incoming messages
typedef struct Message{
    int source, destination, tag;
    double timestamp;
} Message;

Message* create_message(int source, int destination, int tag, double timestamp);
void init_message(Message *message, int source, int destination, int tag, double timestamp);
void send_message(Process *process, Message *message);
void displayMessage(Message *message);

// Posted receives
typedef struct Receive {
    int rank, source, tag;
    double timestamp;
    int sequenceID;
    bool booking[THREAD_COUNT];
} Receive;

Receive* create_receive(int rank, int source, int tag, double timestamp);
void init_receive(Receive *receive, int rank, int source, int tag, double timestamp);
void post_receive(Process *process, Receive *receive);
Receive* EarliestReceive(Receive *noW_receive, Receive *sourceW_receive, Receive *tagW_receive, Receive *bothW_receive, int *earliestIndex);
void displayReceive(Receive *receive);

// Linked list and their nodes for posted receives
typedef struct R_Node {
    Receive *receive;
    R_Node *next;
} R_Node;

typedef struct R_LinkedList {
    R_Node *head, *tail;
} R_LinkedList;

R_Node* create_R_Node(Receive *receive);
R_LinkedList* R_LL_create();
void R_LL_init(R_LinkedList *linkedList);
void R_LL_insert(R_LinkedList *linkedList, Receive *receive);
Receive* R_LL_find(R_LinkedList *linkedList, int source, int tag);
void R_LL_delete(R_LinkedList *linkedList, Receive *receive);
void R_LL_display(R_LinkedList *linkedList);

// Linked list and their nodes for unexpected messages
typedef struct M_Node {
    Message *message;
    M_Node *next;
} M_Node;

typedef struct M_LinkedList {
    M_Node *head, *tail;
} M_LinkedList;

M_Node* create_M_Node(Message *message);
M_LinkedList* M_LL_create();
void M_LL_init(M_LinkedList *linkedList);
void M_LL_insert(M_LinkedList *linkedList, Message *message);
Message* M_LL_find(M_LinkedList *linkedList, int source, int tag);
void M_LL_delete(M_LinkedList *linkedList, Message *message);
void M_LL_display(M_LinkedList *linkedList);

// Hash table containing posted receives
typedef struct R_HashTable {
    R_LinkedList list[HASH_TABLE_SIZE];
} R_HashTable;

int hashFunction(int source, int tag);
R_HashTable* R_HT_create();
void R_HT_init(R_HashTable *table);
void R_HT_insert(R_HashTable *table, Receive *receive);
Receive* R_HT_find(R_HashTable *table, int source, int tag);
void R_HT_delete(R_HashTable *table, int source, int tag);
void R_HT_display(R_HashTable *table);

typedef struct Stats {
    int totalMessages, messagesMatched;
    int totalReceives, receivesMatched;
} Stats;

typedef struct Process {
    int rank, sequenceCounter;
    R_HashTable noWildcardTable, sourceWildcardTable, tagWildcardTable;
    R_LinkedList bothWildcardList;
    M_LinkedList unexpectedMessages;
    Stats stats;
} Process;

Process* create_process(int rank);
void init_process(Process *process, int rank);
int GetProcessIndexFromRank(int rank, Process *processes, int processCount);

#endif