#ifndef DFA_H
#define DFA_H

#define MAX_SIZE 15
#define T_MAX_SIZE 50

typedef struct {
    int from;
    char symbol;
    int to;
} Transition;

typedef struct {
    int num_states;
    char alphabet[MAX_SIZE];
    int alphabet_count;
    int start_s;
    int final_s[MAX_SIZE];
    int final_count;
    Transition transition[T_MAX_SIZE];
    int t_count;
} DFA;

#endif
