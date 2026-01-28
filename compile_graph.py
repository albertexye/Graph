def main():
    INT_SIZE = 4
    input_file = input("input file: ")
    output_file = input("output file: ")
    with open(input_file, "r") as file:
        lines = file.readlines()
    nodes: list[tuple[int, ...]] = []
    for line in lines:
        nodes.append(tuple(sorted(map(int, line.split(",")))))
    with open(output_file, "wb") as file:
        file.write(len(nodes).to_bytes(INT_SIZE, "little"))
        for node in nodes:
            file.write(len(node).to_bytes(INT_SIZE, "little"))
            for neighbor in node:
                file.write(neighbor.to_bytes(INT_SIZE, "little"))


if __name__ == "__main__":
    main()
