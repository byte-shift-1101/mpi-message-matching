#include "mpi_core.h"
#include <string.h>
#include <stdbool.h> // For bool type
#include <time.h>    // For clock()

#define MAX_EVENTS 8000
#define NUM_RANKS 64    // Increased to handle a wider range of ranks from traces

// Enum to differentiate event types
typedef enum {
    EVENT_ARRIVAL,
    EVENT_RECEIVE
} EventType;

// Unified structure to hold any event read from the files
typedef struct {
    EventType type;
    double timestamp;
    int source_rank;
    int target_rank; // This will now be read from the file
    int tag;
} Event;

// Add these global counters at the top after the includes
int total_messages = 0;
int matched_messages = 0;
double total_matching_time = 0.0;

/**
 * @brief Comparison function for qsort to sort events by timestamp.
 */
int compareEvents(const void* a, const void* b) {
    Event* eventA = (Event*)a;
    Event* eventB = (Event*)b;
    if (eventA->timestamp < eventB->timestamp) return -1;
    if (eventA->timestamp > eventB->timestamp) return 1;
    return 0;
}

/**
 * @brief Reads events from a CSV file into the main event array.
 */
int read_events_from_file(const char* filename, EventType type, Event events[], int start_index) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        perror("FATAL: Error opening file");
        fprintf(stderr, "Hint: Make sure '%s' is in the same directory and the Python script ran successfully.\n", filename);
        exit(EXIT_FAILURE);
    }

    char line[256];
    int count = 0;
    
    // Skip header line
    fgets(line, sizeof(line), file);

    while (fgets(line, sizeof(line), file) && (start_index + count) < MAX_EVENTS) {
        int source, dest, tag;
        double timestamp;
        
        // --- MODIFICATION: Read 4 values now, including destination ---
        if (sscanf(line, "%d,%d,%d,%lf", &source, &dest, &tag, &timestamp) == 4) {
            events[start_index + count].type = type;
            events[start_index + count].source_rank = source;
            events[start_index + count].tag = tag;
            events[start_index + count].timestamp = timestamp;
            // --- MODIFICATION: Assign the target rank from the file ---
            events[start_index + count].target_rank = dest; 
            count++;
        }
    }

    fclose(file);
    return count;
}


int main() {
    clock_t simulation_start = clock();
    printf("=== Initializing MPI Simulation with File I/O ===\n");
    
    Event all_events[MAX_EVENTS];
    int event_count = 0;

    // 1. Read all events from files into a single array
    printf("Reading event files...\n");
    int arrivals_read = read_events_from_file("arrivals.csv", EVENT_ARRIVAL, all_events, event_count);
    event_count += arrivals_read;
    printf("-> Read %d message arrival events.\n", arrivals_read);

    int receives_read = read_events_from_file("receives.csv", EVENT_RECEIVE, all_events, event_count);
    event_count += receives_read;
    printf("-> Read %d receive post events.\n", receives_read);
    
    if (event_count == 0) {
        printf("\nERROR: No events were read. Please ensure your .csv files are correct.\n");
        return 1;
    }
    printf("Total events to process: %d\n", event_count);

    // 2. Sort all events chronologically
    printf("Sorting all events by timestamp...\n");
    qsort(all_events, event_count, sizeof(Event), compareEvents);
    printf("Sort complete.\n");

    // 3. Set up the simulation environment
    Rank** ranks = create_simulation(NUM_RANKS);
    // Keep track of which ranks were active to print their status later
    bool active_ranks[NUM_RANKS] = {false}; 

    // 4. Process events in chronological order
    printf("\n=== Starting Simulation Processing ===\n");
    for (int i = 0; i < event_count; i++) {
        Event e = all_events[i];
        
        if (e.target_rank >= NUM_RANKS || e.target_rank < 0) {
            fprintf(stderr, "Warning: Skipping event with out-of-bounds target rank %d.\n", e.target_rank);
            continue;
        }

        active_ranks[e.target_rank] = true;
        
        clock_t match_start = clock();
        
        if (e.type == EVENT_ARRIVAL) {
            total_messages++;
            bool matched = mpi_message_arrive(ranks[e.target_rank], e.source_rank, e.tag, e.timestamp);
            if (matched) {
                matched_messages++;
                total_matching_time += ((double)(clock() - match_start)) / CLOCKS_PER_SEC;
            }
        } else {
            mpi_post_receive(ranks[e.target_rank], e.source_rank, e.tag, e.timestamp);
        }
    }

    double simulation_time = ((double)(clock() - simulation_start)) / CLOCKS_PER_SEC;
    printf("\n=== Simulation Processing Complete ===\n");

    // Print matching statistics
    printf("\n--- Message Matching Statistics ---\n");
    printf("Total Messages Processed: %d\n", total_messages);
    printf("Successfully Matched Messages: %d\n", matched_messages);
    printf("Matching Rate: %.2f%%\n", (float)matched_messages/total_messages * 100);
    printf("Average Matching Time: %.6f seconds\n", total_matching_time/matched_messages);
    printf("Total Simulation Time: %.3f seconds\n", simulation_time);
    printf("Messages Processed per Second: %.2f\n", total_messages/simulation_time);

    // 5. Display final state of all active ranks
    printf("\n--- Final Status of All Active Ranks ---\n");
    for (int i = 0; i < NUM_RANKS; i++) {
        if (active_ranks[i]) {
            print_rank_status(ranks[i]);
        }
    }

    // 6. Print overall simulation statistics
    print_final_stats();

    // 7. Cleanup
    printf("\n=== Tearing Down Simulation ===\n");
    destroy_simulation(ranks, NUM_RANKS);
    printf("Cleanup complete. Exiting.\n");

    return 0;
}
