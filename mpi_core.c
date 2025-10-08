#include "mpi_core.h"
#include <stdio.h>
#include <stdlib.h>

int total_matches = 0;
int total_arrivals = 0;
int total_receives = 0;

Rank** create_simulation(int num_ranks) {
    Rank** ranks = (Rank**)malloc(num_ranks * sizeof(Rank*));
    if (!ranks) {
        perror("Failed to allocate memory for ranks");
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < num_ranks; i++) {
        ranks[i] = (Rank*)malloc(sizeof(Rank));
        if (!ranks[i]) {
            perror("Failed to allocate memory for a rank");
            exit(EXIT_FAILURE);
        }
        ranks[i]->rank_id = i;
        ranks[i]->umq_head = NULL;
        ranks[i]->prq_head = NULL;
    }
    return ranks;
}

void destroy_simulation(Rank** ranks, int num_ranks) {
    for (int i = 0; i < num_ranks; i++) {
        // Free UMQ
        Message* current_msg = ranks[i]->umq_head;
        while (current_msg != NULL) {
            Message* temp = current_msg;
            current_msg = current_msg->next;
            free(temp);
        }
        // Free PRQ
        Receive* current_recv = ranks[i]->prq_head;
        while (current_recv != NULL) {
            Receive* temp = current_recv;
            current_recv = current_recv->next;
            free(temp);
        }
        free(ranks[i]);
    }
    free(ranks);
}

void mpi_post_receive(Rank* rank, int source, int tag, int timestamp) {
    total_receives++;
    printf("[Rank %d] Posts receive for Source: %d, Tag: %d\n", rank->rank_id, source, tag);

    Message* current = rank->umq_head;
    Message* prev = NULL;

    // Search the UMQ for a matching message 
    while (current != NULL) {
        // Note: Wildcard (MPI_ANY_SOURCE, MPI_ANY_TAG) logic would go here.
        if (current->source == source && current->tag == tag) {
            total_matches++;
            printf("  -> Match found in UMQ. Message from Rank %d with Tag %d is consumed.\n", source, tag);
            
            // Unlink the node
            if (prev == NULL) {
                rank->umq_head = current->next;
            } else {
                prev->next = current->next;
            }
            free(current);
            return;
        }
        prev = current;
        current = current->next;
    }

    // No match found, add the receive request to the PRQ 
    printf("  -> No match in UMQ. Adding request to PRQ.\n");
    Receive* new_recv = (Receive*)malloc(sizeof(Receive));
    new_recv->source = source;
    new_recv->tag = tag;
    new_recv->next = rank->prq_head; // Add to head of the list
    new_recv->timestamp = timestamp;
    rank->prq_head = new_recv;
}

void mpi_message_arrive(Rank* dest_rank, int source, int tag, int timestamp) {
    total_arrivals++;
    printf("[Rank %d] Message arrives from Source: %d, Tag: %d\n", dest_rank->rank_id, source, tag);

    Receive* current = dest_rank->prq_head;
    Receive* prev = NULL;

    // Search the PRQ for a matching receive request 
    while (current != NULL) {
        // Note: Wildcard (MPI_ANY_SOURCE, MPI_ANY_TAG) logic would go here.
        if (current->source == source && current->tag == tag) {
            total_matches++;
            printf("  -> Match found in PRQ. Message is consumed.\n");

            // Unlink the node
            if (prev == NULL) {
                dest_rank->prq_head = current->next;
            } else {
                prev->next = current->next;
            }
            free(current);
            return;
        }
        prev = current;
        current = current->next;
    }

    // No match found, add the message to the UMQ 
    printf("  -> No match in PRQ. Adding message to UMQ.\n");
    Message* new_msg = (Message*)malloc(sizeof(Message));
    new_msg->source = source;
    new_msg->tag = tag;
    new_msg->next = dest_rank->umq_head; // Add to head of the list
    new_msg->timestamp = timestamp;
    dest_rank->umq_head = new_msg;
}

void print_rank_status(Rank* rank) {
    printf("\n--- Status for Rank %d ---\n", rank->rank_id);
    
    // Print PRQ
    Receive* r = rank->prq_head;
    printf("  PRQ: ");
    while (r != NULL) {
        printf("[S:%d, T:%d] -> ", r->source, r->tag);
        r = r->next;
    }
    printf("NULL\n");

    // Print UMQ
    Message* m = rank->umq_head;
    printf("  UMQ: ");
    while (m != NULL) {
        printf("[S:%d, T:%d] -> ", m->source, m->tag);
        m = m->next;
    }
    printf("NULL\n------------------------\n\n");
    // Final statistics
    printf("======================================\n");
    printf("         Simulation Complete\n");
    printf("======================================\n");
    printf("Total Message Arrivals: %d\n", total_arrivals);
    printf("Total Receive Posts:    %d\n", total_receives);
    printf("Total Matches Made:     %d\n", total_matches);
    
    float matching_rate = (total_arrivals > 0) ? ((float)total_matches / total_arrivals) * 100 : 0;
    printf("Message Matching Rate:  %.2f%%\n", matching_rate);

    // You would free any remaining nodes in the queues here

}