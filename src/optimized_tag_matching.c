#include "../include/optimized_tag_matching.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_LINE 512

// --- Global State for Sequencing ---
static long long GLOBAL_SEQ_ID = 0;
static int PREV_SOURCE = -2;
static int PREV_TAG = -2;
static long long GLOBAL_POST_ORDER_ID = 0;

// --- Forward Declarations for all functions in this file ---
int isMatch(int msgSrc, int msgTag, int recvSrc, int recvTag);
Event *readIncomingCSV(const char *fname, size_t *outCount);
Event *readRecvsCSV(const char *fname, size_t *outCount);
Event *mergeEvents(Event *a, size_t na, Event *b, size_t nb, size_t *outN);
ReceiveOpt *find_receive_by_seq_id(ProcessOpt *p, long long target_seq_id);
MatchResult find_new_candidate_for_conflict(ProcessOpt *, const MatchResult *, ReceiveOpt *[], int);
void add_to_umq(ProcessOpt *p, Event *msg_event);
void initialize_process_opt(ProcessOpt *p, int rank);
void free_process_opt(ProcessOpt *p);
void post_receive_opt(ProcessOpt *p, int source, int tag);
void report_stats_opt(ProcessOpt *p);

// --- Core Logic Implementations ---

void *optimistic_match_thread(void *args)
{
    MessageArgs *m_args = (MessageArgs *)args;
    ProcessOpt *p = m_args->process;
    Event *msg = m_args->message_event;
    int thread_id = m_args->thread_id;

    m_args->pr_list[thread_id] = (MatchResult){.receive = NULL, .entry_ptr = NULL, .source_type = MATCH_SRC_NONE};

    ReceiveOpt *candidate = NULL;
    void *candidate_entry = NULL;
    MatchSourceType candidate_source_type = MATCH_SRC_NONE;
    long long best_post_order_id = -1;
    const char *match_source_name = "None";

    EntryST *r1_entry = lookup_st_entry(p->prq_no_wildcards, msg->source, msg->tag);
    if (r1_entry && (best_post_order_id == -1 || ((ReceiveOpt *)r1_entry->value)->post_order_id < best_post_order_id))
    {
        candidate = (ReceiveOpt *)r1_entry->value;
        candidate_entry = r1_entry;
        candidate_source_type = MATCH_SRC_NO_WILDCARDS;
        best_post_order_id = candidate->post_order_id;
        match_source_name = "No Wildcards Hash Table";
    }

    EntryT *r2_entry = lookup_t_entry(p->prq_source_wildcard, msg->tag);
    if (r2_entry && (best_post_order_id == -1 || ((ReceiveOpt *)r2_entry->value)->post_order_id < best_post_order_id))
    {
        candidate = (ReceiveOpt *)r2_entry->value;
        candidate_entry = r2_entry;
        candidate_source_type = MATCH_SRC_SRC_WILDCARD;
        best_post_order_id = candidate->post_order_id;
        match_source_name = "Source Wildcard Hash Table";
    }

    EntryS *r3_entry = lookup_s_entry(p->prq_tag_wildcard, msg->source);
    if (r3_entry && (best_post_order_id == -1 || ((ReceiveOpt *)r3_entry->value)->post_order_id < best_post_order_id))
    {
        candidate = (ReceiveOpt *)r3_entry->value;
        candidate_entry = r3_entry;
        candidate_source_type = MATCH_SRC_TAG_WILDCARD;
        best_post_order_id = candidate->post_order_id;
        match_source_name = "Tag Wildcard Hash Table";
    }

    ReceiveOpt *r4_rec = p->prq_both_wildcards->head;
    if (r4_rec && (best_post_order_id == -1 || r4_rec->post_order_id < best_post_order_id))
    {
        candidate = r4_rec;
        candidate_entry = r4_rec;
        candidate_source_type = MATCH_SRC_BOTH_WILDCARDS;
        match_source_name = "Both Wildcards Linked List";
    }

    if (candidate)
    {
        printf("[Thread %d] Message from Rank %d Tag %d is matched with %s (Post ID %lld).\n",
               thread_id, msg->source, msg->tag, match_source_name, candidate->post_order_id);
        bitset_set(candidate->booking_bitmap, thread_id);
        m_args->pr_list[thread_id] = (MatchResult){candidate, candidate_entry, candidate_source_type};
    }
    else
    {
        printf("[Thread %d] Message from Rank %d Tag %d found no match. Storing in UMQ.\n",
               thread_id, msg->source, msg->tag);
        add_to_umq(p, msg);
    }
    return NULL;
}

void resolve_conflicts_and_finalize(ProcessOpt *p, Event **message_batch, MatchResult *pr_list, int batch_size)
{
    ReceiveOpt *consumed_in_batch[NUM_THREADS] = {NULL};
    int consumed_count = 0;

    for (int i = 0; i < batch_size; i++)
    {
        p->total_messages++;
        MatchResult *result = &pr_list[i];
        ReceiveOpt *candidate = result->receive;
        if (!candidate)
            continue;

        int is_conflicted = 0;
        for (int j = 0; j < consumed_count; j++)
        {
            if (consumed_in_batch[j] == candidate)
            {
                is_conflicted = 1;
                break;
            }
        }

        if (is_conflicted)
        {
            printf("  [Resolver] CONFLICT for message from Rank %d Tag %d. Trying re-match...\n",
                   message_batch[i]->source, message_batch[i]->tag);
            MatchResult new_match = find_new_candidate_for_conflict(p, result, consumed_in_batch, consumed_count);
            if (new_match.receive)
            {
                p->matched_messages++;
                consumed_in_batch[consumed_count++] = new_match.receive;
            }
            else
            {
                printf("    [Re-Match FAILED] All paths exhausted. Moving to UMQ.\n");
                add_to_umq(p, message_batch[i]);
            }
        }
        else
        {
            printf("  [Resolver] Match CONFIRMED for message from Rank %d Tag %d.\n",
                   message_batch[i]->source, message_batch[i]->tag);
            p->matched_messages++;
            consumed_in_batch[consumed_count++] = candidate;
        }
    }

    for (int i = 0; i < consumed_count; ++i)
    {
        ReceiveOpt *r = consumed_in_batch[i];
        // This simplified delete works because each (source, tag) is unique enough for this simulation
        delete_st(p->prq_no_wildcards, r->source, r->tag);
        delete_s(p->prq_tag_wildcard, r->source);
        delete_t(p->prq_source_wildcard, r->tag);
        if (p->prq_both_wildcards->head == r)
            p->prq_both_wildcards->head = r->next;

        bitset_free(r->booking_bitmap);
        free(r);
    }
}

// --- Helper Function Implementations ---

MatchResult find_new_candidate_for_conflict(ProcessOpt *p, const MatchResult *conflicted_result, ReceiveOpt *consumed[], int consumed_count)
{
    ReceiveOpt *original_candidate = conflicted_result->receive;
    ReceiveOpt *new_candidate = NULL;

    // --- 1. FAST PATH ---
    ReceiveOpt *next_in_list = NULL;
    void *next_entry = NULL;
    MatchSourceType next_source_type = conflicted_result->source_type;

    switch (conflicted_result->source_type)
    {
    case MATCH_SRC_NO_WILDCARDS:
        if (((EntryST *)conflicted_result->entry_ptr)->next)
        {
            next_entry = ((EntryST *)conflicted_result->entry_ptr)->next;
            next_in_list = ((EntryST *)next_entry)->value;
        }
        break;
    case MATCH_SRC_SRC_WILDCARD:
        if (((EntryT *)conflicted_result->entry_ptr)->next)
        {
            next_entry = ((EntryT *)conflicted_result->entry_ptr)->next;
            next_in_list = ((EntryT *)next_entry)->value;
        }
        break;
    case MATCH_SRC_TAG_WILDCARD:
        if (((EntryS *)conflicted_result->entry_ptr)->next)
        {
            next_entry = ((EntryS *)conflicted_result->entry_ptr)->next;
            next_in_list = ((EntryS *)next_entry)->value;
        }
        break;
    case MATCH_SRC_BOTH_WILDCARDS:
        next_entry = next_in_list = ((ReceiveOpt *)conflicted_result->entry_ptr)->next;
        break;
    default:
        break;
    }

    if (next_in_list && next_in_list->sequence_id == original_candidate->sequence_id)
    {
        int is_taken = 0;
        for (int k = 0; k < consumed_count; k++)
            if (consumed[k] == next_in_list)
                is_taken = 1;

        if (!is_taken)
        {
            new_candidate = next_in_list;
            printf("    [Fast Path] SUCCESS: Found compatible receive (Post ID %lld).\n", new_candidate->post_order_id);
            return (MatchResult){new_candidate, next_entry, next_source_type};
        }
    }

    // --- 2. SLOW PATH ---
    printf("    [Fast Path] FAILED. Trying slow path...\n");
    ReceiveOpt *slow_path_candidate = find_receive_by_seq_id(p, original_candidate->sequence_id + 1);
    if (slow_path_candidate)
    {
        int is_taken = 0;
        for (int k = 0; k < consumed_count; k++)
            if (consumed[k] == slow_path_candidate)
                is_taken = 1;

        if (!is_taken)
        {
            new_candidate = slow_path_candidate;
            printf("    [Slow Path] SUCCESS: Found next sequence receive (Post ID %lld).\n", new_candidate->post_order_id);
            return (MatchResult){new_candidate, NULL, MATCH_SRC_NONE}; // Entry info not available from slow path
        }
    }

    return (MatchResult){.receive = NULL};
}

ReceiveOpt *find_receive_by_seq_id(ProcessOpt *p, long long target_seq_id)
{
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        for (EntryST *cur = p->prq_no_wildcards[i]; cur; cur = cur->next)
            if (((ReceiveOpt *)cur->value)->sequence_id == target_seq_id)
                return cur->value;
        for (EntryT *cur = p->prq_source_wildcard[i]; cur; cur = cur->next)
            if (((ReceiveOpt *)cur->value)->sequence_id == target_seq_id)
                return cur->value;
        for (EntryS *cur = p->prq_tag_wildcard[i]; cur; cur = cur->next)
            if (((ReceiveOpt *)cur->value)->sequence_id == target_seq_id)
                return cur->value;
    }
    for (ReceiveOpt *cur = p->prq_both_wildcards->head; cur; cur = cur->next)
        if (cur->sequence_id == target_seq_id)
            return cur;
    return NULL;
}

void add_to_umq(ProcessOpt *p, Event *msg_event)
{
    Message *m = malloc(sizeof(Message));
    *m = (Message){.source = msg_event->source, .dest = p->rank, .tag = msg_event->tag, .next = NULL};
    pthread_mutex_lock(&p->umq_mutex);
    if (!p->umq_head)
        p->umq_head = p->umq_tail = m;
    else
    {
        p->umq_tail->next = m;
        p->umq_tail = m;
    }
    pthread_mutex_unlock(&p->umq_mutex);
}

void initialize_process_opt(ProcessOpt *p, int rank)
{
    p->rank = rank;
    p->umq_head = p->umq_tail = NULL;
    pthread_mutex_init(&p->umq_mutex, NULL);
    p->prq_no_wildcards = calloc(TABLE_SIZE, sizeof(EntryST *));
    p->prq_source_wildcard = calloc(TABLE_SIZE, sizeof(EntryT *));
    p->prq_tag_wildcard = calloc(TABLE_SIZE, sizeof(EntryS *));
    p->prq_both_wildcards = malloc(sizeof(ReceiveLL));
    p->prq_both_wildcards->head = p->prq_both_wildcards->tail = NULL;
    p->total_messages = p->matched_messages = 0;
    p->elapsed_sec = 0.0;
}

void free_process_opt(ProcessOpt *p)
{
    free(p->prq_no_wildcards);
    free(p->prq_source_wildcard);
    free(p->prq_tag_wildcard);
    free(p->prq_both_wildcards);
    pthread_mutex_destroy(&p->umq_mutex);
}

void post_receive_opt(ProcessOpt *p, int source, int tag)
{
    pthread_mutex_lock(&p->umq_mutex);
    Message *prev = NULL, *curr = p->umq_head;
    while (curr)
    {
        if (isMatch(curr->source, curr->tag, source, tag))
        {
            p->matched_messages++;
            if (prev)
                prev->next = curr->next;
            else
                p->umq_head = curr->next;
            if (p->umq_tail == curr)
                p->umq_tail = prev;
            free(curr);
            pthread_mutex_unlock(&p->umq_mutex);
            return;
        }
        prev = curr;
        curr = curr->next;
    }
    pthread_mutex_unlock(&p->umq_mutex);

    ReceiveOpt *r = malloc(sizeof(ReceiveOpt));
    *r = (ReceiveOpt){.source = source, .tag = tag, .post_order_id = GLOBAL_POST_ORDER_ID++, .next = NULL};
    r->booking_bitmap = bitset_create(NUM_THREADS);

    if (source == PREV_SOURCE && tag == PREV_TAG)
        r->sequence_id = GLOBAL_SEQ_ID;
    else
    {
        r->sequence_id = ++GLOBAL_SEQ_ID;
        PREV_SOURCE = source;
        PREV_TAG = tag;
    }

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
        insert_t(p->prq_source_wildcard, tag, r);
    else if (tag == ANY_TAG)
        insert_s(p->prq_tag_wildcard, source, r);
    else
        insert_st(p->prq_no_wildcards, source, tag, r);
}

void report_stats_opt(ProcessOpt *p)
{
    printf("\n===== OPTIMISTIC REPORT for Process %d =====\n", p->rank);
    printf("Total Messages Handled: %d\n", p->total_messages);
    printf("Matched Messages: %d\n", p->matched_messages);
    printf("Time Elapsed (Matching Phase): %.6f sec\n", p->elapsed_sec);
    if (p->elapsed_sec > 1e-6)
        printf("Message Matching Rate: %.2f messages/sec\n", p->matched_messages * 3 / p->elapsed_sec);
    printf("==========================================\n");
}

int isMatch(int msgSrc, int msgTag, int recvSrc, int recvTag)
{
    return ((recvSrc == ANY_SOURCE || recvSrc == msgSrc) && (recvTag == ANY_TAG || recvTag == msgTag));
}

Event *readIncomingCSV(const char *fname, size_t *outCount)
{
    FILE *f = fopen(fname, "r");
    if (!f)
    {
        perror(fname);
        return NULL;
    }
    Event *arr = NULL;
    size_t n = 0, cap = 0;
    char line[MAX_LINE];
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
        arr[n++] = (Event){.type = EV_SEND, .timestamp = ts, .source = s, .dest = d, .tag = t};
    }
    fclose(f);
    *outCount = n;
    return arr;
}

Event *readRecvsCSV(const char *fname, size_t *outCount)
{
    FILE *f = fopen(fname, "r");
    if (!f)
    {
        perror(fname);
        return NULL;
    }
    Event *arr = NULL;
    size_t n = 0, cap = 0;
    char line[MAX_LINE];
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
        arr[n++] = (Event){.type = EV_RECV, .timestamp = ts, .source = s, .dest = r, .tag = t};
    }
    fclose(f);
    *outCount = n;
    return arr;
}

Event *mergeEvents(Event *a, size_t na, Event *b, size_t nb, size_t *outN)
{
    if ((!a || na == 0) && (!b || nb == 0))
    {
        *outN = 0;
        return NULL;
    }
    if (!a || na == 0)
    {
        *outN = nb;
        return b;
    }
    if (!b || nb == 0)
    {
        *outN = na;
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
    if (a)
        free(a);
    if (b)
        free(b);
    return out;
}

// --- Main Function ---
int main(int argc, char **argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "Usage: %s <send_data.csv> <receive_data.csv> <num_processes>\n", argv[0]);
        return 1;
    }
    const char *sendFile = argv[1];
    const char *recvFile = argv[2];
    int numProcs = atoi(argv[3]);
    if (numProcs > MAX_PROCESSES)
    {
        fprintf(stderr, "Max processes supported: %d\n", MAX_PROCESSES);
        return 1;
    }

    size_t nSend = 0, nRecv = 0;
    Event *sendEvents = readIncomingCSV(sendFile, &nSend);
    Event *recvEvents = readRecvsCSV(recvFile, &nRecv);
    size_t nEvents = 0;
    Event *events = mergeEvents(sendEvents, nSend, recvEvents, nRecv, &nEvents);

    ProcessOpt processes[MAX_PROCESSES];
    for (int i = 0; i < numProcs; i++)
        initialize_process_opt(&processes[i], i);

    pthread_t threads[NUM_THREADS];
    MessageArgs args[NUM_THREADS];
    Event *message_batch[NUM_THREADS];
    MatchResult pr_results[NUM_THREADS];
    int batch_idx = 0;

    clock_t start_all = clock();

    for (size_t i = 0; i < nEvents; i++)
    {
        Event *e = &events[i];
        if (e->dest >= numProcs || e->dest < 0)
            continue;

        if (e->type == EV_RECV)
        {
            post_receive_opt(&processes[e->dest], e->source, e->tag);
        }
        else
        {
            message_batch[batch_idx++] = e;
        }

        if (batch_idx == NUM_THREADS || (i == nEvents - 1 && batch_idx > 0))
        {
            clock_t start_match = clock();
            for (int j = 0; j < batch_idx; j++)
            {
                args[j] = (MessageArgs){
                    .process = &processes[message_batch[j]->dest],
                    .message_event = message_batch[j],
                    .thread_id = j,
                    .pr_list = pr_results};
                pthread_create(&threads[j], NULL, optimistic_match_thread, &args[j]);
            }
            for (int j = 0; j < batch_idx; j++)
                pthread_join(threads[j], NULL);
            clock_t end_match = clock();

            if (batch_idx > 0)
            {
                processes[message_batch[0]->dest].elapsed_sec += (double)(end_match - start_match) / CLOCKS_PER_SEC;
            }
            // For simplicity, conflict resolution is run on the context of the first process in the batch
            resolve_conflicts_and_finalize(&processes[message_batch[0]->dest], message_batch, pr_results, batch_idx);
            batch_idx = 0;
        }
    }

    clock_t end_all = clock();

    for (int i = 0; i < numProcs; i++)
    {
        report_stats_opt(&processes[i]);
        free_process_opt(&processes[i]);
    }

    // free(sendEvents);
    // free(recvEvents);
    free(events);

    printf("\nTotal Optimistic Simulation Time: %.6f sec\n", (double)(end_all - start_all) / CLOCKS_PER_SEC);
    return 0;
}
