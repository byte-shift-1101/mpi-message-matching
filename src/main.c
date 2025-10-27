#include "../include/utils.h"
#include "../include/components.h"
#include "../include/thread_pool.h"

#define VISUALIZE_DELAY 0
#define ITERATIONS 10

Message* GetMessages(int *messageCount);
Receive* GetReceives(int *receiveCount);
int* GetRanks(Message *messages, int messageCount, Receive *receives, int receiveCount, int *rankCount);
void Delay(double seconds);

void initialize(Process **processes, int* processCount, Message **messages, int* messageCount, Receive **receives, int* receiveCount) {
    printf("\nInitializing...\n");

    *messages = GetMessages(messageCount);
    printf("Read %d messages\n", *messageCount);
    *receives = GetReceives(receiveCount);
    printf("Read %d receives\n", *receiveCount);

    int *ranks = GetRanks(*messages, *messageCount, *receives, *receiveCount, processCount);
    *processes = (Process*) calloc(*processCount, sizeof(Process));
    for (int i = 0; i < *processCount; i++) init_process(&(*processes)[i], ranks[i]);
    free(ranks);

    AssignSequenceIDs(*processes, *processCount, *receives, *receiveCount);
    printf("Created %d ranks\n", *processCount);
    printf("Initialization complete...\n");
}

void simulate(Process *processes, int processCount, Message *messages, int messageCount, Receive *receives, int receiveCount) {
    ThreadPool pool;
    init_thread_pool(&pool, processes, processCount);
    int messageIndex = 0, receiveIndex = 0;
    while (messageIndex < messageCount || receiveIndex < receiveCount) {
        double nextReceive = (receiveIndex != receiveCount) ? receives[receiveIndex].timestamp : __DBL_MAX__;
        double nextMessage = (messageIndex != messageCount) ? messages[messageIndex].timestamp : __DBL_MAX__;
        
        if (nextReceive <= nextMessage) {
            int posterRank = receives[receiveIndex].rank;
            int posterIndex = GetProcessIndexFromRank(posterRank, processes, processCount);
            post_receive(&processes[posterIndex], &receives[receiveIndex], &pool);
            receiveIndex++;
            continue;
        }

        Message *messagesSent[THREAD_COUNT];
        int messageSentCount = 0;
        for (int i = 0; i < THREAD_COUNT; i++) {
            if (messageIndex < messageCount && nextMessage < nextReceive) {
                messagesSent[i] = &messages[messageIndex++];
                messageSentCount++;
                nextMessage = (messageIndex != messageCount) ? messages[messageIndex].timestamp : __DBL_MAX__;
            }
        }
        
        ThreadMessages(&pool, messagesSent, messageSentCount);

        Delay(VISUALIZE_DELAY);
    }  
}

int main() {
    int messageCount, receiveCount, processCount;
    Message *messages;
    Receive *receives;
    Process *processes;
    initialize(&processes, &processCount, &messages, &messageCount, &receives, &receiveCount);

    struct timeval start, end;
    long mtime, seconds, useconds;
    gettimeofday(&start, NULL);

    simulate(processes, processCount, messages, messageCount, receives, receiveCount);

    gettimeofday(&end, NULL);
    seconds = end.tv_sec - start.tv_sec;
    useconds = end.tv_usec - start.tv_usec;
    mtime = (seconds * 1000000 + useconds) / OPTIM;

    FILE *fp = fopen("stats.txt", "a");
    if (fp == NULL) {
        fprintf(stderr, "Error opening stats.txt for writing\n");
        return 1;
    }
    fprintf(fp, "%lf\n", (double)(messageCount) / (mtime / 1e6));
    fclose(fp);
    
    printf("\n----- Stats -----\n");
    printf("Elapsed time: %ld microseconds, %lf seconds\n", mtime, mtime / 1e6);
    printf("Message Matching Rate: %lf messages/second\n", (double)(messageCount) / (mtime / 1e6));
    
    printf("\n> Process Stats (Incoming Messages, Posted Receives, Matched, Conflicts, Slow Paths Taken)\n");
    for (int i = 0; i < processCount; i++) {
        if (processes[i].stats.totalMessages > 0 || processes[i].stats.totalReceives > 0) {
            printf("\t");
            StatsDisplay(&processes[i]);
        }
    }

    free(messages);
    /* free Fenwick booking trees inside each receive to avoid leaks */
    for (int i = 0; i < receiveCount; i++) {
        booking_free(&receives[i]);
    }
    free(receives);

    return 0;
}