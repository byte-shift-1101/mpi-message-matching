# mpi-message-matching
Implementing simple MPI, optimistic tag matching and implementing some of our "self-designed" approach



Task A: CPU-Based MPI Message Matching Simulator
This project is an implementation of a discrete-event simulator in C that models the traditional CPU-based message matching mechanism in MPI, as required by Task A of the assignment.

The simulator processes real-world trace data to accurately model the state of each rank's Posted Receive Queue (PRQ) and Unexpected Message Queue (UMQ), providing a detailed log of operations and a final message matching rate.

Project Structure
The project consists of two main components:

Python Preprocessor (clean_data.py): A script that parses raw, unstructured trace files (incoming_raw.txt, receives_raw.txt) and converts them into a clean, consistent CSV format (arrivals.csv, receives.csv) suitable for the C simulator.

C Simulator:

main.c: The main driver program that reads the CSV files, sorts events, and orchestrates the simulation.

mpi_core.c: The core implementation of the MPI matching logic, including queue management and event handling functions.

mpi_core.h: The header file defining the core data structures (Rank, Message, Receive) and function prototypes.

How to Run the Simulation
Follow these two steps to run the simulation.

Step 1: Preprocess the Data
First, run the Python script to convert the raw trace files into the required CSV format.

Make sure you have Python installed.

Place incoming_raw.txt and receives_raw.txt in the same directory as clean_data.py.

Execute the script from your terminal:

python clean_data.py

This will generate two new files: arrivals.csv and receives.csv.

Step 2: Compile and Run the C Simulator
Next, compile the C source files and run the executable.

You will need a C compiler like gcc.

Make sure all C files (main.c, mpi_core.c, mpi_core.h) and the newly generated CSV files are in the same directory.

Compile the program:

gcc main.c mpi_core.c -o simulation

Run the compiled simulator:

./simulation

Expected Output
The program will produce two types of output in the console:

Step-by-Step Log: A detailed, real-time log of every event being processed. This includes messages being matched, queued in the UMQ, or receive requests being posted to the PRQ.

[Rank 0] Message arrives from Source: 1, Tag: 100
  -> Match found in PRQ. Message is consumed.
[Rank 1] Posts receive for Source: 0, Tag: 250
  -> No match in UMQ. Adding request to PRQ.

Final Statistics: After all events are processed, the simulator will print the final state of all active ranks' queues and a summary of the overall simulation, including the total events processed and the final message matching rate.

======================================
         Simulation Complete
======================================
Total Message Arrivals: 3500
Total Receive Posts:    3500
Total Matches Made:     3500
Matching Completion Rate: 100.00%
