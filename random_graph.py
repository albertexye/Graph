import random


def main():
    graph = {0: [1]}
    size = 100
    degree = 3
    available = [0]
    for i in range(1, size):
        graph[i] = [random.choice(available)]
        available.append(i)
    available = set(available)

    while len(available) > 0:
        a, b = random.sample(tuple(available), k=2)
        graph[a].append(b)
        graph[b].append(a)
        if len(graph[a]) == degree:
            available.discard(a)
        if len(graph[b]) == degree:
            available.discard(b)

    graph = list(graph.items())
    graph.sort(key=lambda x: x[0])
    graph = map(lambda x: x[1], graph)
    with open("test_graph_3.txt", "w") as file:
        for node in graph:
            file.write(",".join(map(str, node)) + "\n")


if __name__ == "__main__":
    main()
