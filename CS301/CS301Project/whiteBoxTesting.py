import unittest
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

class TestDSatur(unittest.TestCase):

    def setUp(self):
        random.seed(42)  # For reproducibility

    def test_initialization(self):
        graph = generate_random_graph()
        num_vertices = len(graph)
        sat_degrees = {n: sum(graph[n]) for n in range(num_vertices)}
        
        for node, degree in sat_degrees.items():
            self.assertTrue(0 <= degree < num_vertices)

    def test_color_assignment(self):
        graph = generate_random_graph()
        coloring = DSatur(graph)
        
        for node, color in coloring.items():
            for neighbor in range(len(graph)):
                if graph[node][neighbor] == 1:
                    self.assertNotEqual(color, coloring.get(neighbor))

    def test_random_graphs(self):
        for _ in range(10):  # Run multiple tests to check different graphs
            graph = generate_random_graph()
            coloring = DSatur(graph)
            num_colors = len(set(coloring.values()))

            # Ensure all nodes are colored
            self.assertEqual(len(coloring), len(graph))
            
            # Ensure no adjacent nodes have the same color
            for node in range(len(graph)):
                for neighbor in range(len(graph)):
                    if graph[node][neighbor] == 1:
                        self.assertNotEqual(coloring[node], coloring.get(neighbor))
            
            print(f"Graph with {len(graph)} vertices: {num_colors} colors used")

    def test_edge_cases(self):
        # Test with a single node
        graph = [[0]]
        coloring = DSatur(graph)
        self.assertEqual(coloring[0], 0)

        # Test with a fully connected graph (clique)
        num_vertices = 5
        graph = [[1 if i != j else 0 for j in range(num_vertices)] for i in range(num_vertices)]
        coloring = DSatur(graph)
        self.assertEqual(len(set(coloring.values())), num_vertices)

if __name__ == '__main__':
    unittest.main()
