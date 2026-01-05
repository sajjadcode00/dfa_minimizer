#include "my_fun.h"
#include "dfa.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>


void open_editor(const char *editor, const char *file)
{
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "%s %s", editor, file);
    system(cmd);
}

int read_dfa_file(const char *filename, DFA *dfa)
{
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        perror("fopen");
        return 0;
    }

    dfa->alphabet_count = 0;
    dfa->t_count = 0;
    dfa->final_count = 0;
    
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        trim(line); 
        if (strlen(line) == 0) continue;

        if (strncmp(line, "states:", 7) == 0) {
            sscanf(line + 7, "%d", &dfa->num_states);
        }
        else if (strncmp(line, "alphabet:", 9) == 0) {
            char *p = line + 9;
            char sym[16];
            int offset = 0;

            while (sscanf(p, "%s%n", sym, &offset) == 1) {
                dfa->alphabet[dfa->alphabet_count++] = sym[0];
                p += offset;
            }
        }
        else if (strncmp(line, "start:", 6) == 0) {
            sscanf(line + 6, "%d", &dfa->start_s);
        }
        else if (strncmp(line, "final:", 6) == 0) {
            char *p = line + 6;
            int st;
            int offset = 0;

            while (sscanf(p, "%d%n", &st, &offset) == 1) {
                dfa->final_s[dfa->final_count++] = st;
                p += offset;
            }
        }
        else if (isdigit(line[0])) {
            int from, to;
            char symbol;

            if (sscanf(line, "%d %c %d", &from, &symbol, &to) == 3) {
                Transition *t = &dfa->transition[dfa->t_count++];
                t->from = from;
                t->symbol = symbol;
                t->to = to;
            }
        }
    }

    fclose(fp);
    return 1;
}




void trim(char *s){
    int i = 0;
    while (isspace(s[i]))
        i++;
    memmove(s, s + i, strlen(s + i) + 1);
    for (i = strlen(s) - 1; i >= 0 && isspace(s[i]); i--) {
        s[i] = '\0';
    }
}


bool is_final(DFA *dfa, int state) {
    for (int i = 0; i < dfa->final_count; i++) {
        if (dfa->final_s[i] == state) return true;
    }
    return false;
}

int get_target(DFA *dfa, int from, char symbol) {
    for (int i = 0; i < dfa->t_count; i++) {
        if (dfa->transition[i].from == from && dfa->transition[i].symbol == symbol)
            return dfa->transition[i].to;
    }
    return -1;
}

// Function to remove unreachable states using BFS traversal
void remove_unreachable(DFA *src, DFA *dest) {
    bool visited[MAX_SIZE] = {false};
    int queue[MAX_SIZE];
    int front = 0, rear = 0;
    int map[MAX_SIZE]; // Map Old_ID -> New_ID

    // 1. BFS algorithm to find all reachable states starting from start_s
    visited[src->start_s] = true;
    queue[rear++] = src->start_s;

    while (front < rear) {
        int curr = queue[front++];
        for (int k = 0; k < src->alphabet_count; k++) {
            int target = get_target(src, curr, src->alphabet[k]);
            if (target != -1 && !visited[target]) {
                visited[target] = true;
                queue[rear++] = target;
            }
        }
    }

    // 2. Create a mapping for re-indexing valid states
    int new_id = 0;
    for (int i = 0; i < src->num_states; i++) {
        if (visited[i]) {
            map[i] = new_id++;
        } else {
            map[i] = -1; // Mark as unreachable/removed
        }
    }

    // 3. Construct the destination DFA with cleaned states
    dest->num_states = new_id;
    dest->start_s = map[src->start_s];
    dest->alphabet_count = src->alphabet_count;
    memcpy(dest->alphabet, src->alphabet, MAX_SIZE);
    dest->t_count = 0;
    dest->final_count = 0;

    // Copy Final States
    for (int i = 0; i < src->final_count; i++) {
        if (map[src->final_s[i]] != -1) {
            dest->final_s[dest->final_count++] = map[src->final_s[i]];
        }
    }

    // Copy Transitions (Only if both source and destination are reachable)
    for (int i = 0; i < src->t_count; i++) {
        int u = src->transition[i].from;
        int v = src->transition[i].to;

        if (map[u] != -1 && map[v] != -1) {
            dest->transition[dest->t_count].from = map[u];
            dest->transition[dest->t_count].symbol = src->transition[i].symbol;
            dest->transition[dest->t_count].to = map[v];
            dest->t_count++;
        }
    }
}

// Main Minimization Function
void minimize_dfa(DFA *original, DFA *minimized) {
    // Step 1: Pre-process to remove unreachable states first
    DFA clean_dfa;
    remove_unreachable(original, &clean_dfa);

    if (clean_dfa.num_states == 0) {
        *minimized = clean_dfa;
        return;
    }

    // Step 2: Partition Refinement Algorithm
    int group[MAX_SIZE];      // Current group ID for each state
    int next_group[MAX_SIZE]; // Next group ID calculated in iteration
    int num_groups = 0;

    // Initial Partition: Separate Final states (1) from Non-Final states (0)
    for (int i = 0; i < clean_dfa.num_states; i++) {
        group[i] = is_final(&clean_dfa, i) ? 1 : 0;
    }

    // Refinement Loop: Continue until groups stop changing
    while (1) {
        int g_id = 0;
        for (int i = 0; i < clean_dfa.num_states; i++) {
            int found = -1;
            
            // Check against previously processed states to see if they are equivalent
            for (int j = 0; j < i; j++) {
                // Must be in the same current group to potentially match
                if (group[i] == group[j]) {
                    bool match = true;
                    
                    // Check transitions for all symbols
                    for (int k = 0; k < clean_dfa.alphabet_count; k++) {
                        char sym = clean_dfa.alphabet[k];
                        int t_i = get_target(&clean_dfa, i, sym);
                        int t_j = get_target(&clean_dfa, j, sym);
                        
                        // Determine which group the targets belong to
                        int g_i = (t_i == -1) ? -1 : group[t_i];
                        int g_j = (t_j == -1) ? -1 : group[t_j];

                        // If transitions lead to different groups, states are distinguishable
                        if (g_i != g_j) { match = false; break; }
                    }
                    
                    if (match) {
                        next_group[i] = next_group[j]; // Assign to existing group
                        found = 1;
                        break;
                    }
                }
            }
            if (found == -1) next_group[i] = g_id++; // Create new group
        }

        // Convergence Check: If partition is stable, break loop
        if (memcmp(group, next_group, sizeof(int) * clean_dfa.num_states) == 0) {
            num_groups = g_id;
            break;
        }
        
        // Update groups for next iteration
        memcpy(group, next_group, sizeof(int) * clean_dfa.num_states);
    }

    // Step 3: Construct the Final Minimized DFA using groups as states
    minimized->num_states = num_groups;
    minimized->alphabet_count = clean_dfa.alphabet_count;
    memcpy(minimized->alphabet, clean_dfa.alphabet, MAX_SIZE);
    minimized->t_count = 0;
    minimized->final_count = 0;
    minimized->start_s = group[clean_dfa.start_s];

    for (int g = 0; g < num_groups; g++) {
        int rep = -1;
        // Find a representative state for this group
        for (int i = 0; i < clean_dfa.num_states; i++) {
            if (group[i] == g) { rep = i; break; }
        }

        // If representative is final, the whole group is final
        if (is_final(&clean_dfa, rep))
            minimized->final_s[minimized->final_count++] = g;

        // Add transitions based on group relations
        for (int k = 0; k < clean_dfa.alphabet_count; k++) {
            int target = get_target(&clean_dfa, rep, clean_dfa.alphabet[k]);
            if (target != -1) {
                minimized->transition[minimized->t_count].from = g;
                minimized->transition[minimized->t_count].symbol = clean_dfa.alphabet[k];
                minimized->transition[minimized->t_count].to = group[target];
                minimized->t_count++;
            }
        }
    }
}

void print_dfa(DFA *dfa, const char *title) {
    printf("\n--- %s ---\n", title);
    printf("States: %d, Start: %d\n", dfa->num_states, dfa->start_s);
    printf("Final States: ");
    for(int i=0; i<dfa->final_count; i++) printf("%d ", dfa->final_s[i]);
    printf("\nTransitions:\n");
    for(int i=0; i<dfa->t_count; i++) {
        printf(" %d --(%c)--> %d\n", 
            dfa->transition[i].from, 
            dfa->transition[i].symbol, 
            dfa->transition[i].to);
    }
    printf("--------------------------\n");
}
