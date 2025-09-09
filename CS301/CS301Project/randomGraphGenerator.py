import random

def generate_random_graph():
    num_vertices = random.randint(5, 10)  # Random number of vertices between 5 and 10
    edge_probability = random.uniform(0.3, 0.7)  # Random edge probability between 0.3 and 0.7
    
    graph = [[0] * num_vertices for _ in range(num_vertices)]
    
    for i in range(num_vertices):
        for j in range(i+1, num_vertices):
            if random.random() < edge_probability:
                graph[i][j] = graph[j][i] = 1
    
    return graph

# Example usage:
graph = generate_random_graph()
print("Randomly generated graph:")
for row in graph:
    print(row)
