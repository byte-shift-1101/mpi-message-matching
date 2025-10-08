#include "mpi_core.h"
#include <string.h> // For sscanf

#define MAX_EVENTS 8000 // Total number of events we can load
#define NUM_RANKS 16    // Number of ranks to simulate (can be adjusted)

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
    int target_rank; // For an arrival, this is the destination. For a receive, this is the rank posting it.
    int tag;
} Event;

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
        // We add a specific hint for the user
        fprintf(stderr, "Hint: Make sure '%s' is in the same directory and the Python script ran successfully.\n", filename);
        exit(EXIT_FAILURE);
    }

    char line[128];
    int count = 0;
    
    // Skip header line
    fgets(line, sizeof(line), file);

    while (fgets(line, sizeof(line), file) && (start_index + count) < MAX_EVENTS) {
        int source, tag;
        double timestamp;
        if (sscanf(line, "%d,%d,%lf", &source, &tag, &timestamp) == 3) {
            events[start_index + count].type = type;
            events[start_index + count].source_rank = source;
            events[start_index + count].tag = tag;
            events[start_index + count].timestamp = timestamp;
            // IMPORTANT: Based on the filenames, all events target Rank 0.
            events[start_index + count].target_rank = 0; 
            count++;
        }
    }

    fclose(file);
    return count;
}


int main() {
    printf("=== Initializing MPI Simulation with File I/O ===\n");
    
    // This array will hold all events from both files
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

    // 3. Set up the simulation environment
    Rank** ranks = create_simulation(NUM_RANKS);

    // 4. Process events in chronological order
    printf("\n=== Starting Simulation Processing ===\n");
    for (int i = 0; i < event_count; i++) {
        Event e = all_events[i];
        
        // Ensure the target rank is within our simulation bounds
        if (e.target_rank >= NUM_RANKS) continue;
        
        if (e.type == EVENT_ARRIVAL) {
            mpi_message_arrive(ranks[e.target_rank], e.source_rank, e.tag, e.timestamp);
        } else { // EVENT_RECEIVE
            mpi_post_receive(ranks[e.target_rank], e.source_rank, e.tag, e.timestamp);
        }
    }
    printf("\n=== Simulation Processing Complete ===\n");

    // 5. Display final state of Rank 0
    print_rank_status(ranks[0]);

    // 6. Cleanup
    printf("=== Tearing Down Simulation ===\n");
    destroy_simulation(ranks, NUM_RANKS);

    return 0;
}