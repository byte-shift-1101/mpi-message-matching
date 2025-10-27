#include "../include/components.h"

Process* create_process(int rank) {
    Process* process = (Process*) malloc(sizeof(Process));
    if (process == NULL) {
        fprintf(stderr, "Memory allocation failed for Process\n");
        exit(EXIT_FAILURE);
    }

    init_process(process, rank);
    return process;
}

void init_process(Process *process, int rank) {
    process -> rank = rank;
    R_HT_init(&process -> noWildcardTable);
    R_HT_init(&process -> sourceWildcardTable);
    R_HT_init(&process -> tagWildcardTable);
    R_LL_init(&process -> bothWildcardList);
    M_LL_init(&process -> unexpectedMessages);
    // Initialize stats counters
    process->stats.totalMessages = 0;
    process->stats.totalReceives = 0;
    process->stats.matched = 0;
    process->stats.conflicts = 0;
}

int GetProcessIndexFromRank(int rank, Process *processes, int processCount) {
    for (int i = 0; i < processCount; i++) {
        if (processes[i].rank == rank) return i;
    }
    return -1;
}

void Matched(Process *process, Message *message, Receive *receive, int selectedIndex) {
    switch (selectedIndex) {
    case -1:
        M_LL_delete(&process -> unexpectedMessages, message);
        break;
    case 0:
        R_HT_delete_using_hash(&process -> noWildcardTable, message -> hash);
        break;
    case 1:
        R_HT_delete_using_hash(&process -> sourceWildcardTable, message -> hash);
        break;
    case 2:
        R_HT_delete_using_hash(&process -> tagWildcardTable, message -> hash);
        break;
    case 3:
        R_LL_delete(&process -> bothWildcardList, receive);
        break;
    }

    process -> stats.matched++;

    // printf("Matched %s with %s\n", MessageInfo(message), ReceiveInfo(receive));
}

void StatsDisplay(Process *process) {
    printf("P(%d): (%d, %d, %d, %d, %d)\n",
        process -> rank,
        process -> stats.totalMessages,
        process -> stats.totalReceives,
        process -> stats.matched,
        process -> stats.conflicts,
        process -> stats.slowPathsTaken
    );
}