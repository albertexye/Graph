# Graph Cop-Win Research Project

This project provides a highly optimized toolset for graph theory research, specifically focusing on the **k-cop-win** property of directed graphs against **l robbers**. It implements a state-space search algorithm to determine if a given number of cops can guaranteed a capture against a given number of robbers on a directed graph.

## Overview

The "Cops and Robbers" game is a pursuit-evasion game played on a graph. In this version:
- There are $k$ cops and $l$ robbers.
- Cops and robbers occupy vertices.
- The game is played in rounds. In each round, cops move to adjacent vertices (or stay put), followed by robbers moving to adjacent vertices (or stay put).
- The cops win if they can occupy the same vertices as all robbers (capture).
- A graph is **k-cop-win against l robbers** if the cops have a winning strategy regardless of the robbers' moves.

## Building

### Requirements
- **C Compiler**: `clang` with support for the **C23** standard.
- **Build System**: `make`.

### Build Instructions

To build the project in **release mode** (optimized for performance):
```sh
make release
```
The executable will be located at `build/release/main`.

To build the project in **debug mode**:
```sh
make debug
```
The executable will be located at `build/debug/main`.

To clean the build artifacts:
```sh
make clean
```

## Development

### Language Server Support
To generate a `compile_commands.json` file for language servers (like `clangd`), ensure you have `bear` installed and run:
```sh
./gen_compile_commands.sh
```

## Usage

The program uses a command-based CLI and communicates primarily through `stdin` and `stdout`.

### Common Commands

- `compile_adj`: Compiles a text-based adjacency list to a binary graph format.
- `copwin <k> <l>`: Determines if a graph is k-cop-win against l robbers.
- `info`: Prints metadata about a graph (vertex count, arc count, density, etc.).
- `invert`: Inverts all arcs in a directed graph.
- `i_graph <n> <k> <l>`: Generates a specific class of research graphs (I-graphs).

### Examples

**Compiling and checking a graph:**
```sh
cat my_graph.txt | ./build/release/main compile_adj > my_graph.bin
cat my_graph.bin | ./build/release/main copwin 1 1
```

**Getting graph information:**
```sh
./build/release/main info < my_graph.bin
```

## Technical Details

### State-Space Algorithm
The core algorithm determines cop-win status by performing backwards induction on the state space.
1. **State Representation**: A configuration of $k$ cops and $l$ robbers is represented as a flat index in a state space of size $n^{k+l}$, where $n$ is the number of vertices.
2. **Initialization**: All "capture" configurations (where every robber is co-located with at least one cop) are identified and added to a processing queue.
3. **Backwards Propagation**: The algorithm iteratively propagates the "winning" status backwards. If a configuration is such that for every move the robbers make, they end up in a configuration where the cops can win, that configuration is also marked as a win for the cops.
4. **Efficiency**: The implementation uses bit-level optimizations and multi-threading during the initialization phase to handle large state spaces.

### Arena Allocation
To maximize performance and minimize fragmentation, the project employs an **Arena Allocator**.
- **Performance**: Allocations are simple pointer increments, making them nearly zero-cost.
- **Locality**: Related data structures are kept close in memory, improving CPU cache hit rates.
- **Simplicity**: Entire memory pools can be cleared at once, simplifying lifecycle management.

### Bitmaps
State tracking for the vast state space is handled via a custom `BitMap` implementation. This minimizes the memory footprint, allowing larger graphs and higher numbers of cops/robbers to be analyzed within system RAM.

## Mathematical Details

A directed graph $G = (V, A)$ is $k$-cop-win against $l$ robbers if there exists a strategy for the cops such that for any initial placement and any strategy of the robbers, the cops can eventually capture all robbers.

The state space is defined as $V^k \times V^l$.
- A cop configuration is an element of $V^k$.
- A robber configuration is an element of $V^l$.
- The total number of states is $|V|^{k+l}$.

The algorithm computes the set of winning states $W \subseteq V^k \times V^l$ for the cops. The graph is $k$-cop-win if there exists a cop placement $c \in V^k$ such that for all robber placements $r \in V^l$, $(c, r) \in W$.
