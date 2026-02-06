# Dataflow Dependency Calculator

A dataflow dependency analyzer for the Computer Architecture course (046267) at the Technion. This project implements a dataflow graph analysis tool that calculates instruction dependencies and execution depths for out-of-order execution simulation.

## Table of Contents
- [Overview](#overview)
- [Features](#features)
- [Architecture](#architecture)
- [Building](#building)
- [Usage](#usage)
- [API Reference](#api-reference)
- [Input Format](#input-format)
- [Output Format](#output-format)
- [Examples](#examples)

## Overview

In out-of-order processors, instructions can execute as soon as their dependencies are resolved, not necessarily in program order. This tool analyzes a program trace to:

1. **Build a dependency graph**: Identify RAW (Read-After-Write) dependencies between instructions
2. **Calculate execution depth**: Determine the earliest cycle each instruction can execute
3. **Find critical path**: Compute the longest execution path through the program

## Features

- **RAW Dependency Detection**: Automatically identifies true data dependencies
- **Dependency Graph Construction**: Builds a directed acyclic graph (DAG) of instruction dependencies
- **Depth Calculation**: Computes the dataflow depth for each instruction
- **Critical Path Analysis**: Determines the program's total execution depth
- **Configurable Latencies**: Supports different latencies for each opcode

## Architecture

### Dataflow Graph Structure

```
            ENTRY
           /  |  \
          /   |   \
         v    v    v
       [I0] [I1] [I2]   <- Instructions with no dependencies (depth = 0)
         \   /     |
          \ /      |
           v       v
         [I3]    [I4]   <- Instructions depending on previous ones
           \      /
            \    /
             v  v
            [I5]        <- Instruction with multiple dependencies
              |
              v
            EXIT
```

### Dependency Detection

For each instruction, the analyzer tracks:
- **src1 dependency**: Which instruction last wrote to the first source register
- **src2 dependency**: Which instruction last wrote to the second source register

Dependencies are marked as `-1` if the source depends on the "Entry" node (no prior writer).

### Depth Calculation

The depth of an instruction is calculated as:
```
depth[inst] = max(depth[dep1] + latency[dep1], depth[dep2] + latency[dep2])
```

Where `dep1` and `dep2` are the instructions that the current instruction depends on.

## Building

### Using Make
```bash
make
```

### Manual Compilation
```bash
gcc -O2 -o dflow_calc dflow_main.c dflow_calc.c -Wall
```

## Usage

```bash
./dflow_calc <opcodes_latency_file> <program_trace_file> [queries...]
```

### Query Types
- `p<N>` - Get the dependency depth of instruction N
- `d<N>` - Get the dependencies of instruction N

### Example
```bash
./dflow_calc opcode.dat example1.in d4 d7 p12
```

## API Reference

### `analyzeProg`
```c
ProgCtx analyzeProg(const unsigned int opsLatency[], 
                    const InstInfo progTrace[], 
                    unsigned int numOfInsts);
```
Analyzes the program and builds the dependency graph.

### `getInstDepth`
```c
int getInstDepth(ProgCtx ctx, unsigned int theInst);
```
Returns the dataflow dependency depth of an instruction in clock cycles.

### `getInstDeps`
```c
int getInstDeps(ProgCtx ctx, unsigned int theInst, 
                int *src1DepInst, int *src2DepInst);
```
Returns the instruction indices that a given instruction depends upon.

### `getProgDepth`
```c
int getProgDepth(ProgCtx ctx);
```
Returns the longest execution path (critical path) of the program.

### `freeProgCtx`
```c
void freeProgCtx(ProgCtx ctx);
```
Frees resources associated with the program context.

## Input Format

### Opcodes Latency File
One latency value per line (for opcodes 0, 1, 2, ...):
```
1
2
3
1
```

### Program Trace File
Each line: `<opcode> <dst_reg> <src1_reg> <src2_reg>`
```
0 1 2 3
1 4 1 5
2 6 4 1
```

## Output Format

```
getProgDepth()==<total_depth>
getDepDepth(<inst>)==<depth>
getInstDeps(<inst>)=={<src1_dep>, <src2_dep>}
```

## Examples

### Example 1: Simple Chain
```
# Program:
0 1 2 3    # I0: R1 = R2 op R3
1 4 1 5    # I1: R4 = R1 op R5 (depends on I0)
2 6 4 1    # I2: R6 = R4 op R1 (depends on I0, I1)
```

Dependencies:
- I0: Entry, Entry (no dependencies)
- I1: I0, Entry (depends on I0 for R1)
- I2: I1, I0 (depends on I1 for R4, I0 for R1)

### Example 2: Parallel Instructions
```
0 1 2 3    # I0: R1 = R2 op R3
0 4 5 6    # I1: R4 = R5 op R6 (independent)
1 7 1 4    # I2: R7 = R1 op R4 (depends on I0, I1)
```

Both I0 and I1 can execute in parallel (depth = 0).
I2 must wait for both (depth = max latency of I0, I1).

## Project Structure

```
dataflow-calculator/
├── dflow_calc.h      # API header with function declarations
├── dflow_main.c      # Main driver program
├── dflow_calc.c      # Dataflow analyzer implementation
├── makefile          # Build configuration
└── README.md         # This file
```

## Algorithm Complexity

- **Time Complexity**: O(n) where n is the number of instructions
- **Space Complexity**: O(n + r) where r is the number of registers used

## License

This project is part of the Computer Architecture course (046267) at the Technion - Israel Institute of Technology.

## Authors

**Bashar Sulieman**

Course: 046267 Computer Architecture  
Institution: Technion - Israel Institute of Technology
