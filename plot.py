import matplotlib.pyplot as plt
import numpy as np

# --- Data from your observations ---

# Labels for each bar on the x-axis
labels = [
    'CPU-Based', 
    'Optimistic\n(2 Threads)', 'Optimistic\n(4 Threads)', 'Optimistic\n(6 Threads)', 
    'Optimistic\n(8 Threads)', 'My Optimized\n(T=0.01, L=4)', 'My Optimized\n(T=0.05, L=6)'
]

# Corresponding message matching rates (messages/sec)
matching_rates = [
    57618.10, 
    18024.28, 20700.30, 17288.56, 16814.47,
    17312.71, 16401.01
]

# Assign colors based on algorithm type for clarity
colors = ['#1f77b4'] + ['#ff7f0e'] * 4 + ['#2ca02c'] * 2

# --- Plotting Logic ---

# Create a new figure with a specified size
plt.style.use('seaborn-v0_8-whitegrid')
fig, ax = plt.subplots(figsize=(12, 7))

# Create the bar chart
bars = ax.bar(labels, matching_rates, color=colors)

# Add title and labels
ax.set_title('Comparison of MPI Message Matching Algorithm Performance', fontsize=16, weight='bold')
ax.set_ylabel('Message Matching Rate (messages/sec)', fontsize=12)
ax.set_xlabel('Algorithm and Configuration', fontsize=12)

# Rotate x-axis labels for better readability
plt.xticks(rotation=15, ha='right')

# Add the value on top of each bar for easier reading
for bar in bars:
    yval = bar.get_height()
    ax.text(bar.get_x() + bar.get_width()/2.0, yval + 500, f'{yval:,.2f}', ha='center', va='bottom')

# Set y-axis limit to give some space above the highest bar
ax.set_ylim(0, max(matching_rates) * 1.15)

# Create custom legend handles
legend_handles = [
    plt.Rectangle((0,0),1,1, color='#1f77b4', ec="k"),
    plt.Rectangle((0,0),1,1, color='#ff7f0e', ec="k"),
    plt.Rectangle((0,0),1,1, color='#2ca02c', ec="k")
]
ax.legend(legend_handles, ['CPU-Based', 'Optimistic (Fixed Batch)', 'My Optimized (Dynamic Batch)'], fontsize=11)

# Ensure everything fits nicely
plt.tight_layout()

# Save the plot to a file
# This will create 'comparison_plot.png' in the same directory as the script
plt.savefig('comparison_plot.png', dpi=300)

print("Plot saved as comparison_plot.png")

# Display the plot
plt.show()
