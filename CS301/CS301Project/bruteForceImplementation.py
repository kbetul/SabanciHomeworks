import networkx as nx
import matplotlib.pyplot as plt
import random

def isSafeToColor(graph, color, v, c):
    for i in range(len(graph)):
        if graph[v][i] == 1 and color[i] == c:
            return False
    return True

def graphColoring(graph, m, color, v):
    if v == len(graph):
        return len(set(color)), color  # Return the number of unique colors used and the coloring list

    for c in range(1, m + 1):
        if isSafeToColor(graph, color, v, c):
            color[v] = c
            num_colors, coloring = graphColoring(graph, m, color, v + 1)
            if num_colors:
                return num_colors, coloring
            color[v] = 0
    return None, None  # Return None when no valid coloring is found

def generate_random_graph():
    num_vertices = random.randint(4, 10)  # Random number of vertices between 4 and 10
    edge_probability = random.uniform(0.3, 0.7)
    G = nx.Graph() # Generate an empty graph
    G.add_nodes_from(range(num_vertices))
    
    # Connect each node to at least one other node
    for i in range(num_vertices):
        target_node = random.choice(list(G.nodes())) # Randomly select another node and connect them
        while target_node == i:  # Ensure we don't select the same node
            target_node = random.choice(list(G.nodes()))
        G.add_edge(i, target_node)
    
    # Add edges between other nodes with the specified probability
    for i in range(num_vertices):
        for j in range(i+1, num_vertices):
            if not G.has_edge(i, j) and random.random() < edge_probability:
                G.add_edge(i, j)
    
    # Convert the graph to an adjacency matrix
    graph = nx.adjacency_matrix(G).todense().tolist()
    return graph


def matrix_to_graph(matrix, coloring):
    num_vertices = len(matrix)
    default_color = 0  # Default color for vertices not present in the graph
    G = nx.Graph()

    # Add all vertices to the graph
    for i in range(num_vertices):
        G.add_node(i)

    # Assign colors to nodes based on graph coloring
    node_colors = [default_color] * num_vertices  # Initialize with default color for all vertices
    for i in range(num_vertices):
        for j in range(num_vertices):
            if matrix[i][j] == 1:
                G.add_edge(i, j)
                node_colors[i] = coloring[i]  # Update color for vertices present in the graph

    return G, node_colors

# Initial testing
num_samples = 20
for i in range(num_samples):
    graph = generate_random_graph()


    num_vertices = len(graph)
    coloring = [0] * num_vertices
    min_colors, coloring = graphColoring(graph, num_vertices, coloring, 0)
    print(f"Sample {i+1}: Number of vertices: {num_vertices}, Minimum number of colors needed: {min_colors}")

    # Convert adjacency matrix to NetworkX graph and assign colors
    G, node_colors = matrix_to_graph(graph, coloring)

    # Plot the graph with colored nodes
    plt.figure()
    nx.draw(G, with_labels=True, node_color=node_colors, cmap=plt.cm.rainbow, node_size=500)
    plt.title(f"Sample {i+1}: Random Graph with Minimum Coloring")
    plt.show()
