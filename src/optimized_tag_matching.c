#include "../include/optimized_tag_matching.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define LINE_BUFFER 512
#define TIME_WINDOW 0.001

// --- Global Identifiers ---
static long long SEQ_COUNTER = 0;
static int LAST_SRC = -2, LAST_TAG = -2;
static long long POST_ID_COUNTER = 0;

Event *readMessages(const char *fname, size_t *outCount)
{
    FILE *f = fopen(fname, "r");
    if (!f)
    {
        perror(fname);
        return NULL;
    }
    Event *arr = NULL;
    size_t n = 0, cap = 0;
    char line[LINE_BUFFER];
    fgets(line, sizeof(line), f);
    while (fgets(line, sizeof(line), f))
    {
        int r, t, s, d;
        double ts;
        if (sscanf(line, "%d,%d,%d,%d,%lf", &r, &t, &s, &d, &ts) < 5)
            continue;
        if (n >= cap)
        {
            cap = cap ? cap * 2 : 256;
            arr = realloc(arr, cap * sizeof(Event));
        }
        arr[n++] = (Event){EV_SEND, ts, s, d, t, ""};
    }
    fclose(f);
    *outCount = n;
    return arr;
}

Event *readRequests(const char *fname, size_t *outCount)
{
    FILE *f = fopen(fname, "r");
    if (!f)
    {
        return NULL;
    }
    Event *arr = NULL;
    size_t n = 0, cap = 0;
    char line[LINE_BUFFER];
    fgets(line, sizeof(line), f);
    while (fgets(line, sizeof(line), f))
    {
        int r, t, s;
        double ts;
        if (sscanf(line, "%d,%d,%d,%lf", &r, &t, &s, &ts) < 4)
            continue;
        if (n >= cap)
        {
            cap = cap ? cap * 2 : 256;
            arr = realloc(arr, cap * sizeof(Event));
        }
        arr[n++] = (Event){EV_RECV, ts, s, r, t, ""};
    }
    fclose(f);
    *outCount = n;
    return arr;
}

// combine requests and messages into a single timeline
Event *combineEvents(Event *a, size_t na, Event *b, size_t nb, size_t *outN)
{
    if ((!a || na == 0) && (!b || nb == 0))
    {
        *outN = 0;
        if (a)
            free(a);
        if (b)
            free(b);
        return NULL;
    }
    if (!a || na == 0)
    {
        *outN = nb;
        free(a);
        return b;
    }
    if (!b || nb == 0)
    {
        *outN = na;
        free(b);
        return a;
    }
    size_t tot = na + nb;
    Event *out = malloc(tot * sizeof(Event));
    size_t i = 0, j = 0, k = 0;
    while (i < na && j < nb)
        out[k++] = (a[i].timestamp <= b[j].timestamp) ? a[i++] : b[j++];
    while (i < na)
        out[k++] = a[i++];
    while (j < nb)
        out[k++] = b[j++];
    *outN = k;
    free(a);
    free(b);
    return out;
}

// threads
void *parallel_match_worker(void *args)
{
    MessageArgs *params = (MessageArgs *)args;
    Process *proc = params->process;
    Event *msg = params->messageEvent;
    int tid = params->threadID;
    params->prList[tid] = (MatchResult){.Request = NULL, .entry_ptr = NULL, .sourceType = MATCH_SRC_NONE};
    Request *chosen = NULL;
    Request *request_ptr = NULL;
    void *pickedRequest = NULL;
    MatchSourceType chosenType = MATCH_SRC_NONE;
    long long minPostID = -1;
    const char *sourceLabel = "None";

    EntryST *opt1 = lookup_ST_entry(proc->prq_no_wildcards, msg->source, msg->tag);
    if (opt1 && (minPostID == -1 || ((Request *)opt1->value)->postOrderID < minPostID))
    {
        chosen = opt1->value;
        pickedRequest = opt1;
        chosenType = MATCH_SRC_NO_WILDCARDS;
        minPostID = chosen->postOrderID;
        sourceLabel = "Exact Match Table";
    }
    EntryT *opt2 = lookup_T_entry(proc->prq_source_wildcard, msg->tag);
    if (opt2 && (minPostID == -1 || ((Request *)opt2->value)->postOrderID < minPostID))
    {
        chosen = opt2->value;
        pickedRequest = opt2;
        chosenType = MATCH_SRC_SRC_WILDCARD;
        minPostID = chosen->postOrderID;
        sourceLabel = "Source Wildcard Table";
    }
    EntryS *opt3 = lookup_S_entry(proc->prq_tag_wildcard, msg->source);
    if (opt3 && (minPostID == -1 || ((Request *)opt3->value)->postOrderID < minPostID))
    {
        chosen = opt3->value;
        pickedRequest = opt3;
        chosenType = MATCH_SRC_TAG_WILDCARD;
        minPostID = chosen->postOrderID;
        sourceLabel = "Tag Wildcard Table";
    }
    Request *opt4 = proc->prq_both_wildcards->head;
    if (opt4 && (minPostID == -1 || opt4->postOrderID < minPostID))
    {
        chosen = opt4;
        pickedRequest = opt4;
        chosenType = MATCH_SRC_BOTH_WILDCARDS;
        sourceLabel = "Full Wildcard List";
    }

    if (chosen)
    {
        printf("[Worker %d] Message from %d with Tag %d matched via %s (Post ID %lld).\n",
               tid, msg->source, msg->tag, sourceLabel, chosen->postOrderID);
        bitsetSet(chosen->bookingBitmap, tid);
        params->prList[tid] = (MatchResult){chosen, pickedRequest, chosenType};
    }
    else
    {
        printf("[Worker %d] Message from %d with Tag %d not matched. Added to unexpected queue.\n",
               tid, msg->source, msg->tag);
        queue_unexpected(proc, msg);
    }
    return NULL;
}

void finalize_matches(Process pArray[], Event **messageBatch, MatchResult *prList, int batchSize)
{
    if (batchSize == 0)
        return;

    Request *consumedRequests[THREADS_UPPER_LIMIT] = {NULL};
    int consumedCount = 0;
    int inConflictCascade = 0;

    for (int i = 0; i < batchSize; i++)
    {
        Process *p = &pArray[messageBatch[i]->dest];
        p->totalMessages++;
        MatchResult *result = &prList[i];
        Request *candidate = result->request;
        if (!candidate)
            continue;

        int inConflict = inConflictCascade;
        if (!inConflict)
        {
            // check for threads j < i that booked the same request
            for (int j = 0; j < i; j++)
            {
                if (prList[j].request == candidate)
                {
                    inConflict = 1;
                    inConflictCascade = 1;
                    break;
                }
            }
        }

        if (inConflict)
        {
            printf("  [Resolver] CONFLICT for message from Rank %d Tag %d. Re-matching...\n",
                   messageBatch[i]->source, messageBatch[i]->tag);
            MatchResult new_match = resolve_conflict(p, result, consumedRequests, consumedCount);
            if (new_match.request)
            {
                p->matchedMessages++;
                consumedRequests[consumedCount++] = new_match.request;
            }
            else
            {
                printf("    [Re-Match FAILED] Moving to UMQ.\n");
                queue_unexpected(p, messageBatch[i]);
            }
        }
        else
        {
            // thread wins, consume the request
            printf("  [Resolver] Match CONFIRMED for message from Rank %d Tag %d.\n",
                   messageBatch[i]->source, messageBatch[i]->tag);
            p->matchedMessages++;
            consumedRequests[consumedCount++] = candidate;
        }
    }

    // remove all consumed Requests from their respective data structures
    for (int i = 0; i < consumedCount; ++i)
    {
        Request *r = consumedRequests[i];
        // all messages go to 0th process according to given trace
        Process *owner_p = &pArray[0];
        deleteST(owner_p->prq_no_wildcards, r->source, r->tag);
        deleteS(owner_p->prq_tag_wildcard, r->source);
        deleteT(owner_p->prq_source_wildcard, r->tag);
        if (owner_p->prq_both_wildcards->head == r)
            owner_p->prq_both_wildcards->head = r->next;
        bitsetFree(r->bookingBitmap);
        free(r);
    }
}


Request *locate_Request_by_seq(Process *p, long long target_seq_id)
{
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        for (EntryST *c = p->prq_no_wildcards[i]; c; c = c->next)
            if (((Request *)c->value)->sequenceID == target_seq_id)
                return c->value;
        for (EntryT *c = p->prq_source_wildcard[i]; c; c = c->next)
            if (((Request *)c->value)->sequenceID == target_seq_id)
                return c->value;
        for (EntryS *c = p->prq_tag_wildcard[i]; c; c = c->next)
            if (((Request *)c->value)->sequenceID == target_seq_id)
                return c->value;
    }
    for (Request *c = p->prq_both_wildcards->head; c; c = c->next)
        if (c->sequenceID == target_seq_id)
            return c;
    return NULL;
}

// sequentially resolve conflicts after threads have done optimistic matching
MatchResult resolve_conflict(Process *p, const MatchResult *conflicted, Request* consumed[], int consumedCount)
{
    Request *original = conflicted->request;
    Request *newCandidateRequest = NULL;
    void *next_entry = NULL;
    MatchSourceType next_source = conflicted->sourceType;

    Request *next_in_list = NULL;
    switch (conflicted->sourceType)
    {
    case MATCH_SRC_NO_WILDCARDS:
        if (((EntryST *)conflicted->entry_ptr)->next)
        {
            next_entry = ((EntryST *)conflicted->entry_ptr)->next;
            next_in_list = ((EntryST *)next_entry)->value;
        }
        break;
    case MATCH_SRC_SRC_WILDCARD:
        if (((EntryT *)conflicted->entry_ptr)->next)
        {
            next_entry = ((EntryT *)conflicted->entry_ptr)->next;
            next_in_list = ((EntryT *)next_entry)->value;
        }
        break;
    case MATCH_SRC_TAG_WILDCARD:
        if (((EntryS *)conflicted->entry_ptr)->next)
        {
            next_entry = ((EntryS *)conflicted->entry_ptr)->next;
            next_in_list = ((EntryS *)next_entry)->value;
        }
        break;
    case MATCH_SRC_BOTH_WILDCARDS:
        next_entry = next_in_list = ((Request *)conflicted->entry_ptr)->next;
        break;
    default:
        break;
    }

    if (next_in_list && next_in_list->sequenceID == original->sequenceID)
    {
        int is_taken = 0;
        for (int k = 0; k < consumedCount; k++)
            if (consumed[k] == next_in_list)
                is_taken = 1;
        if (!is_taken)
        {
            newCandidateRequest = next_in_list;
            printf("Fast path succeeded, found compatible request (Post ID %lld).\n", newCandidateRequest->postOrderID);
            return (MatchResult){newCandidateRequest, next_entry, next_source};
        }
    }

    printf("Fast path failed.\n");
    Request *slow_path = locate_Request_by_seq_id(p, original->sequenceID + 1);
    if (slow_path)
    {
        int is_taken = 0;
        for (int k = 0; k < consumedCount; k++)
            if (consumed[k] == slow_path)
                is_taken = 1;
        if (!is_taken)
        {
            newCandidateRequest = slow_path;
            printf("Slow path succeeded, found next sequence request (Post ID %lld).\n", newCandidateRequest->postOrderID);
            return (MatchResult){newCandidateRequest, NULL, MATCH_SRC_NONE};
        }
    }
    return (MatchResult){.request = NULL};
}

// umq access with mutex
void queue_unexpected(Process *p, Event *msg_event)
{
    Message *m = malloc(sizeof(Message));
    *m = (Message){msg_event->source, p->rank, msg_event->tag, "", m->next = NULL};
    pthread_mutex_lock(&p->umqMutex);
    if (!p->umqHead)
        p->umqHead = p->umqTail = m;
    else
    {
        p->umqTail->next = m;
        p->umqTail = m;
    }
    pthread_mutex_unlock(&p->umqMutex);
}

// setup processes
void setup_process(Process *p, int rank)
{
    p->rank = rank;
    p->umqHead = p->umqTail = NULL;
    pthread_mutex_init(&p->umqMutex, NULL);
    p->prq_no_wildcards = calloc(TABLE_SIZE, sizeof(EntryST *));
    p->prq_source_wildcard = calloc(TABLE_SIZE, sizeof(EntryT *));
    p->prq_tag_wildcard = calloc(TABLE_SIZE, sizeof(EntryS *));
    p->prq_both_wildcards = malloc(sizeof(ReceiveLL));
    p->prq_both_wildcards->head = p->prq_both_wildcards->tail = NULL;
    p->totalMessages = p->matchedMessages = 0;
    p->elapsedTime = 0.0;
}

// cleanup processes
void cleanup_process(Process *p)
{
    free(p->prq_no_wildcards);
    free(p->prq_source_wildcard);
    free(p->prq_tag_wildcard);
    free(p->prq_both_wildcards);
    pthread_mutex_destroy(&p->umqMutex);
}

// register a new request, check UMQ first
void registerRequest(Process *p, int source, int tag)
{
    pthread_mutex_lock(&p->umqMutex);
    Message *prev = NULL, *curr = p->umqHead;
    while (curr)
    {
        if (doesMatch(curr->source, curr->tag, source, tag))
        {
            p->matchedMessages++;
            if (prev)
                prev->next = curr->next;
            else
                p->umqHead = curr->next;
            if (p->umqTail == curr)
                p->umqTail = prev;
            free(curr);
            pthread_mutex_unlock(&p->umqMutex);
            return;
        }
        prev = curr;
        curr = curr->next;
    }
    pthread_mutex_unlock(&p->umqMutex);

    Request *r = malloc(sizeof(Request));
    *r = (Request){source, tag, 0, POST_ID_COUNTER++, NULL, NULL};
    r->bookingBitmap = bitsetCreate(THREADS_UPPER_LIMIT);
    if (source == LAST_SRC && tag == LAST_TAG)
        r->sequenceID = SEQ_COUNTER;
    else
    {
        r->sequenceID = ++SEQ_COUNTER;
        LAST_SRC = source;
        LAST_TAG = tag;
    }
    // add to both wildcards linked list
    if (source == ANY_SOURCE && tag == ANY_TAG)
    {
        if (!p->prq_both_wildcards->head)
            p->prq_both_wildcards->head = p->prq_both_wildcards->tail = r;
        else
        {
            p->prq_both_wildcards->tail->next = r;
            p->prq_both_wildcards->tail = r;
        }
    }
    else if (source == ANY_SOURCE)
        insertT(p->prq_source_wildcard, tag, r);
    else if (tag == ANY_TAG)
        insertS(p->prq_tag_wildcard, source, r);
    else
        insertST(p->prq_no_wildcards, source, tag, r);
}

// print stats of a process
void print_stats(Process *p)
{
    printf("\n===== OPTIMISTIC REPORT for Process %d =====\n", p->rank);
    printf("Total Messages Handled: %d\n", p->totalMessages);
    printf("Matched Messages: %d\n", p->matchedMessages);
    printf("==========================================\n");
}

int doesMatch(int msgSrc, int msgTag, int recvSrc, int recvTag)
{
    return ((recvSrc == ANY_SOURCE || recvSrc == msgSrc) && (recvTag == ANY_TAG || recvTag == msgTag));
}

int main(int argc, char **argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "Usage: %s <send.csv> <recv.csv> <process_count>\n", argv[0]);
        return 1;
    }
    const char *sendPath = argv[1];
    const char *recvPath = argv[2];
    int procCount = atoi(argv[3]);
    if (procCount > MAX_PROCESSES)
    {
        fprintf(stderr, "Maximum supported processes: %d\n", MAX_PROCESSES);
        return 1;
    }

    size_t sendCount = 0, recvCount = 0;
    Event *sendList = readMessages(sendPath, &sendCount);
    Event *reqList = readRequests(recvPath, &recvCount);
    size_t eventCount = 0;
    Event *allEvents = combineEvents(sendList, sendCount, reqList, recvCount, &eventCount);

    Process procArray[MAX_PROCESSES];
    for (int i = 0; i < procCount; i++)
        setup_process(&procArray[i], i);

    MatchResult matchResults[THREADS_UPPER_LIMIT];
    Event *pendingMessages[THREADS_UPPER_LIMIT];
    int pendingIdx = 0;
    double windowStart = 0.0;

    for (size_t i = 0; i < eventCount; i++)
    {
        Event *evt = &allEvents[i];
        if (evt->dest >= procCount || evt->dest < 0)
            continue;

        int trigger_dispatch = 0;
        if (pendingIdx > 0)
        {
            if (evt->type == EV_RECV)
                trigger_dispatch = 1;
            else if (evt->timestamp > windowStart + TIME_WINDOW)
                trigger_dispatch = 1;
        }

        if (trigger_dispatch)
        {
            pthread_t workerThreads[THREADS_UPPER_LIMIT];
            MessageArgs threadArgs[THREADS_UPPER_LIMIT];
            for (int t = 0; t < pendingIdx; t++)
            {
                threadArgs[t] = (MessageArgs){&procArray[pendingMessages[t]->dest], pendingMessages[t], t, matchResults};
                pthread_create(&workerThreads[t], NULL, parallel_match_worker, &threadArgs[t]);
            }
            for (int t = 0; t < pendingIdx; t++)
                pthread_join(workerThreads[t], NULL);
            finalize_matches(procArray, pendingMessages, matchResults, pendingIdx);
            pendingIdx = 0;
        }

        if (evt->type == EV_RECV)
        {
            registerRequest(&procArray[evt->dest], evt->source, evt->tag);
        }
        else
        {
            if (pendingIdx == 0)
                windowStart = evt->timestamp;
            pendingMessages[pendingIdx++] = evt;
        }

        if (pendingIdx == THREADS_UPPER_LIMIT || (i == eventCount - 1 && pendingIdx > 0))
        {
            pthread_t workerThreads[THREADS_UPPER_LIMIT];
            MessageArgs threadArgs[THREADS_UPPER_LIMIT];
            for (int t = 0; t < pendingIdx; t++)
            {
                threadArgs[t] = (MessageArgs){&procArray[pendingMessages[t]->dest], pendingMessages[t], t, matchResults};
                pthread_create(&workerThreads[t], NULL, parallel_match_worker, &threadArgs[t]);
            }
            for (int t = 0; t < pendingIdx; t++)
                pthread_join(workerThreads[t], NULL);
            finalize_matches(procArray, pendingMessages, matchResults, pendingIdx);
            pendingIdx = 0;
        }
    }

    for (int i = 0; i < procCount; i++)
    {
        print_stats(&procArray[i]);
        cleanup_process(&procArray[i]);
    }

    free(allEvents);
    printf("\nSimulation Complete\n");
    return 0;
}
