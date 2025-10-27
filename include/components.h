#ifndef COMPONENTS_H
#define COMPONENTS_H

#include "utils.h"
#include "fenwick_tree.h"

#define WILDCARD -1

typedef struct Message Message;
typedef struct Receive Receive;
typedef struct R_Node R_Node;
typedef struct R_LinkedList R_LinkedList;
typedef struct R_HashTable R_HashTable;
typedef struct M_Node M_Node;
typedef struct M_LinkedList M_LinkedList;
typedef struct Process Process;
typedef struct ThreadPool ThreadPool;
typedef struct ThreadArgs ThreadArgs;

// Incoming messages
typedef struct Message{
    int source, destination, tag;
    unsigned int hash;
    double timestamp;
} Message;

Message* create_message(int source, int destination, int tag, double timestamp);
void init_message(Message *message, int source, int destination, int tag, double timestamp);
void send_message(Process *process, Message *message, ThreadArgs *args);
char* MessageInfo(Message *message);

// Posted receives
typedef struct Receive {
    int rank, source, tag;
    double timestamp;
    int sequenceID;
    FenwickTree *booking; // Fenwick tree (size THREAD_COUNT) to store bookings as 0/1 per thread (1-based internally)
} Receive;

Receive* create_receive(int rank, int source, int tag, double timestamp);
void init_receive(Receive *receive, int rank, int source, int tag, double timestamp);
void post_receive(Process *process, Receive *receive, ThreadPool *pool);
R_Node* EarliestReceive(R_Node *noW_receive, R_Node *sourceW_receive, R_Node *tagW_receive, R_Node *bothW_receive, int threadIndex, int *earliestIndex);
void AssignSequenceIDs(Process *processes, int processCount, Receive *receives, int receiveCount);
char* ReceiveInfo(Receive *receive);

// Booking helpers using Fenwick tree
static inline void booking_set(Receive *r, int threadIndex) {
    if (!r || !r->booking) return;
    int pos = threadIndex + 1; // fenwick uses 1-based
    int curr = queryFenwickTree(r->booking, pos) - queryFenwickTree(r->booking, pos - 1);
    if (curr == 0) updateFenwickTree(r->booking, pos, 1);
}

static inline void booking_clear(Receive *r, int threadIndex) {
    if (!r || !r->booking) return;
    int pos = threadIndex + 1;
    int curr = queryFenwickTree(r->booking, pos) - queryFenwickTree(r->booking, pos - 1);
    if (curr == 1) updateFenwickTree(r->booking, pos, -1);
}

static inline bool booking_get(Receive *r, int threadIndex) {
    if (!r || !r->booking) return false;
    int pos = threadIndex + 1;
    int curr = queryFenwickTree(r->booking, pos) - queryFenwickTree(r->booking, pos - 1);
    return curr == 1;
}

// Return true if any thread with index < threadIndex has booked this receive
static inline bool booking_any_before(Receive *r, int threadIndex) {
    if (!r || !r->booking) return false;
    if (threadIndex <= 0) return false;
    // queryFenwickTree is 1-based; asking for prefix of size `threadIndex`
    int sum = queryFenwickTree(r->booking, threadIndex);
    return sum > 0;
}

static inline void booking_free(Receive *r) {
    if (!r) return;
    if (r->booking) {
        freeFenwickTree(r->booking);
        r->booking = NULL;
    }
}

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
R_Node* R_LL_find(R_LinkedList *linkedList, int source, int tag);
R_Node* R_LL_find_using_hash(R_LinkedList *linkedList, unsigned int hash);
void R_LL_delete(R_LinkedList *linkedList, Receive *receive);
void R_LL_display(R_LinkedList *linkedList, ThreadPool *pool);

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
Message* M_LL_find_using_hash(M_LinkedList *linkedList, unsigned int hash);
void M_LL_delete(M_LinkedList *linkedList, Message *message);
void M_LL_display(M_LinkedList *linkedList, ThreadPool *pool);

// Hash table containing posted receives
typedef struct R_HashTable {
    R_LinkedList list[HASH_TABLE_SIZE];
} R_HashTable;

unsigned int hashFunction(int source, int tag);
R_HashTable* R_HT_create();
void R_HT_init(R_HashTable *table);
void R_HT_insert(R_HashTable *table, Receive *receive);
R_Node* R_HT_find(R_HashTable *table, int source, int tag);
R_Node* R_HT_find_using_hash(R_HashTable *table, unsigned int hash);
void R_HT_delete(R_HashTable *table, int source, int tag);
void R_HT_delete_using_hash(R_HashTable *table, unsigned int hash);
void R_HT_display(R_HashTable *table, ThreadPool *pool);

typedef struct Stats {
    int totalMessages,  totalReceives, matched, conflicts, slowPathsTaken;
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
void Matched(Process *process, Message *message, Receive *receive, int selectedIndex);
void StatsDisplay(Process *process);

#endif