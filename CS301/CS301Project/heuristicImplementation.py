import networkx as nx
import matplotlib.pyplot as plt
import random

def generate_random_graph():
    num_vertices = random.randint(5, 10)  # Random number of vertices between 5 and 10
    edge_probability = random.uniform(0.3, 0.7)  # Random edge probability between 0.3 and 0.7

    # Initialize graph with no edges
    graph = [[0] * num_vertices for _ in range(num_vertices)]
    
    # Ensure the graph is connected by generating a spanning tree
    vertices = list(range(num_vertices))
    random.shuffle(vertices)
    
    # Create a spanning tree
    for i in range(1, num_vertices):
        v1 = vertices[i]
        v2 = vertices[random.randint(0, i-1)]
        graph[v1][v2] = graph[v2][v1] = 1

    # Add additional edges based on the edge probability
    for i in range(num_vertices):
        for j in range(i+1, num_vertices):
            if graph[i][j] == 0 and random.random() < edge_probability:
                graph[i][j] = graph[j][i] = 1
    
    return graph


def DSatur(adjacency_matrix, lc=None):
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


def graph_from_adjacency_matrix(adjacency_matrix):
    elements = {}

    def insert_node(n):
        elements[n] = []

    def insert_nodes(nodes):
        for n in nodes:
            insert_node(n)

    def add_edge(u, v):
        elements[u].append(v)
        elements[v].append(u)

    def add_edges(edges):
        for edge in edges:
            add_edge(*edge)

    def degree(n):
        return len(elements[n])

    insert_nodes(range(len(adjacency_matrix)))
    add_edges([(i, j) for i in range(len(adjacency_matrix)) for j in range(len(adjacency_matrix)) if adjacency_matrix[i][j] == 1])

    return elements, degree


def example():
    num_samples = 20
    for i in range(num_samples):
        graph = generate_random_graph()
        g, degree = graph_from_adjacency_matrix(graph)
        out = DSatur(graph)
        print(f"Sample {i+1}: Number of vertices: {len(g)}, Minimum number of colors needed: {len(set(out.values()))}")
        
        G, node_colors = matrix_to_graph(graph, out)
        nx.draw(G, with_labels=True, node_color=node_colors, cmap=plt.cm.rainbow)
        plt.show()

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

    # Update node colors based on the coloring dictionary
    for node, color in coloring.items():
        node_colors[node] = color

    return G, node_colors


example()
