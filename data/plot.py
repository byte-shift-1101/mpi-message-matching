import matplotlib.pyplot as plt
import numpy as np

# --- Data from your observations ---

# Labels for each bar on the x-axis
labels = [
    'CPU-Based', 
    'Optimistic\n(4 Threads)',
]

# Corresponding message matching rates (messages/sec)
matching_rates = [
    39046.33, 
    49940.46
]

# Assign colors based on algorithm type for clarity
colors = ["#e81010"] + ["#40c76d"]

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
    plt.Rectangle((0,0),1,1, color='#e81010', ec="k"),
    plt.Rectangle((0,0),1,1, color='#40c76d', ec="k")
]
ax.legend(legend_handles, ['CPU-Based', 'Optimistic (Fixed Batch)'], fontsize=11)

# Ensure everything fits nicely
plt.tight_layout()

# Save the plot to a file
# This will create 'comparison_plot.png' in the same directory as the script
plt.savefig('comparison_plot.png', dpi=300)

print("Plot saved as comparison_plot.png")

# Display the plot
plt.show()
