import re

def clean_data(input_file, output_file, is_arrival_file):
    """
    Robustly parses raw trace data into a clean CSV file with a destination column.
    Arrivals format: (some_rank) tag source dest timestamp (>= 5 cols)
    Receives format: rank(dest) tag source timestamp (>= 4 cols)
    """
    cleaned_lines = []
    
    print(f"Processing {input_file}...")
    
    try:
        with open(input_file, 'r', encoding='utf-8') as f:
            for line in f:
                # Find all numbers (integers or floats) in the line
                numbers = re.findall(r'[\d\.]+', line)
                
                try:
                    if is_arrival_file and len(numbers) >= 5:
                        # Expects: (some_rank, tag, source, dest, timestamp, ...)
                        tag = numbers[1]
                        source = numbers[2]
                        dest = numbers[3] # Capture the destination rank
                        timestamp = numbers[4]
                        cleaned_lines.append(f"{source},{dest},{tag},{timestamp}\n")
                    elif not is_arrival_file and len(numbers) >= 4:
                        # Expects: (rank_posting, tag, source, timestamp, ...)
                        # The rank posting the receive IS the destination for the event.
                        dest = numbers[0] 
                        tag = numbers[1]
                        source = numbers[2]
                        timestamp = numbers[3]
                        cleaned_lines.append(f"{source},{dest},{tag},{timestamp}\n")
                except IndexError:
                    # Skip malformed lines where numbers are missing
                    # print(f"Skipping malformed line: {line.strip()}")
                    pass
    except FileNotFoundError:
        print(f"ERROR: The input file '{input_file}' was not found.")
        print("Please make sure the file is in the same directory as the script.")
        return

    if not cleaned_lines:
        print(f"WARNING: No valid data was parsed from {input_file}. It might be empty or in an unexpected format.")
        return

    with open(output_file, 'w', encoding='utf-8') as f:
        # Add the new 'dest' column to the header
        f.write("source,dest,tag,timestamp\n")
        f.writelines(cleaned_lines)
    
    print(f"Successfully cleaned data and saved {len(cleaned_lines)} lines to {output_file}")


# --- Main Execution ---
# Ensure your raw text files are named 'incoming_raw.txt' and 'receives_raw.txt'
# and are in the same directory as this script.
print("--- Starting Data Cleaning Process ---")
clean_data('incoming_raw.txt', 'arrivals.csv', is_arrival_file=True)
clean_data('receives_raw.txt', 'receives.csv', is_arrival_file=False)
print("--- Data Cleaning Complete ---")
