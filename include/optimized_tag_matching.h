#pragma once

#include <pthread.h>
#include "bitset.h"
#include "hash_implementation.h"

// --- Constants and Enums ---
#define NUM_THREADS 4
#define THREADS_UPPER_LIMIT 6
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

typedef struct Request {
    int source, tag;
    long long sequenceID;
    long long postOrderID;
    BitSet *bookingBitmap;
    struct Request *next;
} Request;

typedef struct ReceiveLL {
    Request *head, *tail;
} ReceiveLL;

typedef struct MatchResult {
    Request* request;
    void* entry_ptr;
    MatchSourceType sourceType;
} MatchResult;

typedef struct Process {
    int rank;
    EntryST **prq_no_wildcards;
    EntryT **prq_source_wildcard;
    EntryS **prq_tag_wildcard;
    ReceiveLL *prq_both_wildcards;
    Message *umqHead, *umqTail;
    pthread_mutex_t umqMutex;
    int totalMessages, matchedMessages;
    double elapsedTime;
} Process;

typedef struct MessageArgs {
    Process *process;
    Event *messageEvent;
    int threadID;
    MatchResult *prList;
} MessageArgs;
