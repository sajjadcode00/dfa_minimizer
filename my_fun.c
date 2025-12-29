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


// Helper: Check if a state is a final state
bool is_final_state(DFA *dfa, int state) {
    for (int i = 0; i < dfa->final_count; i++) {
        if (dfa->final_s[i] == state) return true;
    }
    return false;
}

// Helper: Get target state for a given symbol. Returns -1 if no transition exists.
int get_target(DFA *dfa, int from, char symbol) {
    for (int i = 0; i < dfa->t_count; i++) {
        if (dfa->transition[i].from == from && dfa->transition[i].symbol == symbol) {
            return dfa->transition[i].to;
        }
    }
    return -1;
}

// Main Minimization Function
void minimize_dfa(DFA *original, DFA *minimized) {
    int groups[MAX_SIZE];       // Current group ID for each state
    int next_groups[MAX_SIZE];  // Next iteration group IDs
    int num_groups = 0;

    // 1. Initial Partition: Separate Final (1) and Non-Final (0) states
    for (int i = 0; i < original->num_states; i++) {
        groups[i] = is_final_state(original, i) ? 1 : 0;
    }
    
    // If all are final or all non-final, we start with 1 group, otherwise 2
    // But logically, the Refinement loop handles the count adjustment automatically.

    // 2. Partition Refinement Loop
    while (true) {
        int current_group_id = 0;
        
        // Re-group states based on current groups and transitions
        for (int i = 0; i < original->num_states; i++) {
            // Check if state 'i' is equivalent to any existing group representative 'j'
            int found_group = -1;
            
            for (int j = 0; j < i; j++) {
                // To be equivalent:
                // 1. Must have been in the same group previously
                // 2. Must transition to the same group for ALL symbols
                if (groups[i] == groups[j]) {
                    bool match = true;
                    for (int k = 0; k < original->alphabet_count; k++) {
                        char sym = original->alphabet[k];
                        int target_i = get_target(original, i, sym);
                        int target_j = get_target(original, j, sym);
                        
                        // Get group IDs of targets (handle -1 for dead states)
                        int g_i = (target_i == -1) ? -1 : groups[target_i];
                        int g_j = (target_j == -1) ? -1 : groups[target_j];

                        if (g_i != g_j) {
                            match = false;
                            break;
                        }
                    }
                    
                    if (match) {
                        next_groups[i] = next_groups[j]; // Join j's new group
                        found_group = 1;
                        break;
                    }
                }
            }

            // If no equivalent group found, start a new one
            if (found_group == -1) {
                next_groups[i] = current_group_id++;
            }
        }

        // Check termination: if partition didn't change (group count stable)
        // Note: We simply compare the 'groups' array with 'next_groups' logic
        // But simpler: if number of groups equals previous iteration's distinct groups?
        // Let's use memcmp to see if the partition structure stabilized.
        if (memcmp(groups, next_groups, sizeof(int) * original->num_states) == 0) {
            num_groups = current_group_id;
            break;
        }

        // Update groups for next iteration
        memcpy(groups, next_groups, sizeof(int) * original->num_states);
    }

    // 3. Construct Minimized DFA
    minimized->num_states = num_groups;
    minimized->alphabet_count = original->alphabet_count;
    memcpy(minimized->alphabet, original->alphabet, MAX_SIZE);
    
    minimized->t_count = 0;
    minimized->final_count = 0;

    // Set Start State
    minimized->start_s = groups[original->start_s];

    // Build Transitions and Final States
    // We iterate 0..num_groups-1 to find a representative for each group
    for (int g = 0; g < num_groups; g++) {
        int rep = -1;
        // Find a state belonging to group 'g'
        for (int i = 0; i < original->num_states; i++) {
            if (groups[i] == g) {
                rep = i;
                break;
            }
        }

        if (rep == -1) continue; // Should not happen

        // Add to Final States if representative is final
        if (is_final_state(original, rep)) {
            minimized->final_s[minimized->final_count++] = g;
        }

        // Add Transitions for this group
        for (int k = 0; k < original->alphabet_count; k++) {
            char sym = original->alphabet[k];
            int target = get_target(original, rep, sym);
            
            if (target != -1) {
                minimized->transition[minimized->t_count].from = g;
                minimized->transition[minimized->t_count].symbol = sym;
                minimized->transition[minimized->t_count].to = groups[target];
                minimized->t_count++;
            }
        }
    }
}


void print_dfa(DFA *dfa, const char *title) {
    printf("\n========================================\n");
    printf(" %s\n", title);
    printf("========================================\n");
    
    // 1. نمایش تعداد و وضعیت حالت‌ها
    printf("Number of States: %d\n", dfa->num_states);
    printf("Start State: %d\n", dfa->start_s);

    // 2. نمایش حروف الفبا
    printf("Alphabet: { ");
    for (int i = 0; i < dfa->alphabet_count; i++) {
        printf("'%c'%s", dfa->alphabet[i], (i < dfa->alphabet_count - 1) ? ", " : "");
    }
    printf(" }\n");

    // 3. نمایش حالت‌های پایانی
    printf("Final States: { ");
    if (dfa->final_count == 0) {
        printf("None");
    } else {
        for (int i = 0; i < dfa->final_count; i++) {
            printf("%d%s", dfa->final_s[i], (i < dfa->final_count - 1) ? ", " : "");
        }
    }
    printf(" }\n");

    // 4. نمایش جدول انتقال‌ها (Transitions)
    printf("\n--- Transitions ---\n");
    if (dfa->t_count == 0) {
        printf("No transitions defined.\n");
    } else {
        printf("From Input To\n");
        printf("---- ----- --\n");
        for (int i = 0; i < dfa->t_count; i++) {
            printf(" %-6d %-6c %d\n", 
                   dfa->transition[i].from, 
                   dfa->transition[i].symbol, 
                   dfa->transition[i].to);
        }
    }
    printf("========================================\n\n");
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
