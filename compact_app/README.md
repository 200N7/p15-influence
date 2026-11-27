# Influence Pulse - Compact Interactive Edition

A self-contained interactive version of Influence Pulse, built as a single-file C11 desktop application using the Win32 API and GDI.

This directory is a compact visual implementation of the larger P15 Social Network Influence Analysis project in the repository root. The main repository contains the broader modular implementation, while this edition packages the core DAA concepts into one interactive application.

## Project Model

Influence Pulse models a social network as a directed weighted graph:

- Users are vertices.
- Directed relationships are edges.
- Edge weights represent influence probabilities.
- Two scenarios are available: Normal Network and Viral Shock.
- Results are recalculated from the active graph and user input.

## DAA Modules

1. Dijkstra - Most probable influence path using -log(probability)
2. Merge Sort - Influencer ranking
3. Kruskal + DSU - k-community detection
4. 0/1 Knapsack - Campaign planning under a budget
5. Ford-Fulkerson / Max Flow-Min Cut - Network capacity and bottlenecks
6. KMP - Post and hashtag pattern search
7. Huffman Coding - Lossless text compression

## Interactive Features

- Normal Network / Viral Shock switching
- Interactive source and target selection
- Reachable and unreachable path handling
- Top influencer ranking and rank badges
- Adjustable community count
- Adjustable campaign budget
- Maximum Flow = Minimum Cut verification
- Editable KMP message and pattern
- Match positions, comparison count, overlapping matches and LPS table
- Editable Huffman input
- Character frequencies, Huffman codes and compression comparison
- Input validation and edge-case handling

## Build

Requirements:

- Windows
- GCC / MinGW
- Win32 API and GDI

Compile:

    gcc -std=c11 -Wall -Wextra -Wpedantic P15_Influence_Pulse.c -o P15_Influence_Pulse.exe -mwindows -lgdi32 -lm

Run:

    ./P15_Influence_Pulse.exe

## Directory Structure

    compact_app/
    |-- P15_Influence_Pulse.c
    |-- README.md
    |-- data/
    |   `-- influence_pulse_overview.csv
    `-- docs/
        `-- screenshots/

## Relationship to the Main Project

The repository root represents the larger modular P15 Social Network Influence Analysis project.

The compact_app directory is intentionally separate. It provides a self-contained C11 implementation designed for live demonstration, visualization, algorithm analysis and viva explanation.

## Course Context

Design and Analysis of Algorithms (DAA)

Influence Pulse - Social Network Influence and Community Analysis