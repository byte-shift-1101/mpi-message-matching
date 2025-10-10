#pragma once

#include <pthread.h>
#include "bitset.h"
#include "hash_implementation.h"

// --- Constants and Enums ---
#define NUM_THREADS 4
#define MAX_PROCESSES 128
#define TABLE_SIZE 65536
#define ANY_SOURCE -1
#define ANY_TAG -1

typedef enum { EV_SEND, EV_RECV } EventType;
typedef enum {
    MATCH_SRC_NONE,
    MATCH_SRC_NO_WILDCARDS,
    MATCH_SRC_SRC_WILDCARD,
    MATCH_SRC_TAG_WILDCARD,
    MATCH_SRC_BOTH_WILDCARDS
} MatchSourceType;

// --- Data Structures ---
typedef struct Message {
    int source, dest, tag;
    char data[128];
    struct Message *next;
} Message;

typedef struct Event {
    EventType type;
    double timestamp;
    int source, dest, tag;
    char data[128];
} Event;

typedef struct ReceiveOpt {
    int source, tag;
    long long sequence_id;
    long long post_order_id;
    BitSet *booking_bitmap;
    struct ReceiveOpt *next;
} ReceiveOpt;

typedef struct ReceiveLL {
    ReceiveOpt *head, *tail;
} ReceiveLL;

typedef struct MatchResult {
    ReceiveOpt* receive;
    void* entry_ptr;
    MatchSourceType source_type;
} MatchResult;

typedef struct ProcessOpt {
    int rank;
    EntryST **prq_no_wildcards;
    EntryT **prq_source_wildcard;
    EntryS **prq_tag_wildcard;
    ReceiveLL *prq_both_wildcards;
    Message *umq_head, *umq_tail;
    pthread_mutex_t umq_mutex;
    int total_messages, matched_messages;
    double elapsed_sec;
} ProcessOpt;

typedef struct MessageArgs {
    ProcessOpt *process;
    Event *message_event;
    int thread_id;
    MatchResult *pr_list;
} MessageArgs;

// --- Function Prototypes ---
void *optimistic_match_thread(void *args);
void resolve_conflicts_and_finalize(ProcessOpt *p, Event **message_batch, MatchResult *pr_list, int batch_size);