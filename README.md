> *"The one who has departed will never return..."* > - *Dariush(Cheshme man)*


# DFA Minimizer in C 🚀

An efficient and optimized implementation for **Deterministic Finite Automata (DFA) Minimization** written in **C**.
This project reduces the number of states in a DFA to the minimum possible while strictly preserving the language recognized by the machine.

## 📋 Features

* **Unreachable State Removal:** Identifies and eliminates states that cannot be reached from the start state.
* **Minimization Algorithm:** Implements the **Partition Refinement** algorithm (similar to Hopcroft's method) to merge equivalent states.
* **Memory Management:** Uses optimized data structures to handle states and transitions efficiently.
* **Clear Output:** Displays the structure of the DFA both before and after the minimization process.

## 🛠️ Algorithms Used

The minimization process consists of two main stages:

1. **Cleanup (Reachability Analysis):**
    * Uses **Breadth-First Search (BFS)** to traverse all paths starting from the initial state.
    * Any state not visited during this traversal is marked as unreachable and removed from the DFA.

2. **Minimization (Partition Refinement):**
    * Initially partitions states into two groups: **Final States** and **Non-Final States**.
    * Iteratively refines these groups based on transition behaviors.
    * If two states currently in the same group transition to different groups on the same input symbol, they are split (distinguished).
    * This process repeats until the groups become stable (no further changes occur).

## 🚀 How to Run

Follow these steps to compile and run the project in a terminal/Linux environment:

### 1. Compilation
Use `gcc` to compile the source code, There is MAKEFILE so:
```bash
make
and then:
```bash
./dfa_minimization

