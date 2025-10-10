#ifndef MPI_CORE_H
#define MPI_CORE_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

// A node in the Unexpected Message Queue (UMQ)
typedef struct Message {
    int source;
    int tag;
    double timestamp; // Changed to double to match main.c
    struct Message* next;
} Message;

// A node in the Posted Receive Queue (PRQ)
typedef struct Receive {
    int source;
    int tag;
    double timestamp; // Changed to double to match main.c
    struct Receive* next;
} Receive;

// Encapsulates the state of a single simulated rank
typedef struct {
    int rank_id;
    Message* umq_head; // Head of the Unexpected Message Queue
    Receive* prq_head; // Head of the Posted Receive Queue
} Rank;


// --- Function Prototypes ---

/**
 * @brief Initializes the simulation environment for a number of ranks.
 * @param num_ranks The total number of ranks to simulate.
 * @return A pointer to an array of Rank pointers.
 */
Rank** create_simulation(int num_ranks);

/**
 * @brief Frees all memory associated with the simulation.
 * @param ranks The array of Rank pointers.
 * @param num_ranks The total number of ranks.
 */
void destroy_simulation(Rank** ranks, int num_ranks);

/**
 * @brief Simulates a rank posting a receive request.
 * It first searches the UMQ for a match. If none is found, the request is added to the PRQ.
 * @param rank The rank posting the receive.
 * @param source The expected source rank of the message.
 * @param tag The expected tag of the message.
 * @param timestamp The simulation time of the event.
 */
void mpi_post_receive(Rank* rank, int source, int tag, double timestamp);

/**
 * @brief Simulates a message arriving at a destination rank.
 * It first searches the PRQ for a match. If none is found, the message is added to the UMQ.
 * @param dest_rank The destination rank of the message.
 * @param source The source rank of the message.
 * @param tag The tag of the message.
 * @param timestamp The simulation time of the event.
 */
bool mpi_message_arrive(Rank* dest_rank, int source, int tag, double timestamp);

/**
 * @brief A utility function to print the current state of a rank's queues.
 * @param rank The rank whose status is to be printed.
 */
void print_rank_status(Rank* rank);

/**
 * @brief Prints the final, global statistics for the entire simulation.
 */
void print_final_stats();


#endif // MPI_CORE_H
