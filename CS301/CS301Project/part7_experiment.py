import random
import networkx as nx

# Heuristic Algorithm
def heuristic(adjacency_matrix, lc=None):
    num_nodes = len(adjacency_matrix)
    list_colors = [i for i in range(num_nodes)] if lc is None else lc
    sat_degrees = {n: sum(adjacency_matrix[n]) for n in range(num_nodes)}
    output = {}

    colored = 0
    while colored < num_nodes:
        node = max(
            range(num_nodes),
            key=lambda n: (
                sat_degrees[n],
                sum(adjacency_matrix[n])
            )
        )
        neighbor_colors = [output[n] for n in output if adjacency_matrix[node][n] == 1]

        for color in list_colors:
            if color not in neighbor_colors:
                output[node] = color
                sat_degrees[node] = 0
                for n in range(num_nodes):
                    if adjacency_matrix[node][n] == 1 and n not in output:
                        sat_degrees[n] += 1
                break
        colored += 1

    return output

# Generating Random Graphs
def generate_random_graph(size):
    edge_probability = random.uniform(0.3, 0.7)
    G = nx.gnp_random_graph(size, edge_probability)

    # Convert the graph to an adjacency matrix
    graph = nx.adjacency_matrix(G).todense().tolist()
    return graph

# Calculate Minimum Graph Coloring for both algorithms
def calculate_graph_coloring(graph):
    # Heuristic Algorithm
    out = heuristic(graph)
    heuristic_coloring = max(out.values()) + 1

    # Exact Algorithm (Greedy Coloring)
    num_nodes = len(graph)
    colors = [0] * num_nodes
    for node in range(num_nodes):
        used_colors = set(colors[neighbor] for neighbor, is_neighbor in enumerate(graph[node]) if is_neighbor)
        for color in range(num_nodes):
            if color not in used_colors:
                colors[node] = color
                break
    exact_coloring = max(colors) + 1

    return min(exact_coloring, heuristic_coloring), heuristic_coloring

# Input sizes
input_sizes = [1,10, 20, 30, 40, 50, 60, 70, 80, 90, 100]

# Print the results
print("Input Size\tExact Algorithm Minimum Graph Coloring\tHeuristic Algorithm Min Graph Coloring\tRatio of Heuristic/Exact")
for size in input_sizes:
    exact_coloring, heuristic_coloring = calculate_graph_coloring(generate_random_graph(size))
    ratio = heuristic_coloring / exact_coloring if exact_coloring != 0 else 0
    print(f"{size}\t\t{exact_coloring}\t\t\t\t\t\t{heuristic_coloring}\t\t\t\t\t\t{ratio:.2f}")
