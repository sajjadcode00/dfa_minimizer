#include "my_fun.h"
#include "dfa.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>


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
        exit(1);
    }

    dfa->alphabet_count = 0;
    dfa->t_count = 0;
    dfa->final_count = 0;
    
    // states
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "states:", 7) == 0) {
            sscanf(line + 7, "%d", &dfa->num_states);
        }
        
        // alphabet
        else if (strncmp(line, "alphabet:", 9) == 0) {
            char *p = line + 9;
            char sym[16];
            while (sscanf(p, "%s", sym) == 1) {
                dfa->alphabet[dfa->alphabet_count++] = sym[0];
                p += strlen(sym);
            }
        }
        
        // start
        else if (strncmp(line, "start:", 6) == 0) {
            sscanf(line + 6, "%d", &dfa->start_s);
        }

        // final
        else if (strncmp(line, "final:", 6) == 0) {
            char *p = line + 6;
            int st;
            while (sscanf(p, "%d", &st) == 1) {
                dfa->final_s[dfa->final_count++] = st;

                while (*p && *p != ' ')
                    p++;
                while (*p == ' ')
                    p++;
            }
        }

        // transition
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

void trim(char *s)
{
    int i = 0;
    while (isspace(s[i]))
        i++;
    memmove(s, s + i, strlen(s + i) + 1);
    for (i = strlen(s) - 1; i >= 0 && isspace(s[i]); i--) {
        s[i] = '\0';
    }
}
