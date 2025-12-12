#ifndef MY_FUN_H
#define MY_FUN_H

#include "dfa.h"

void open_editor(const char *editor, const char *file);
int read_dfa_file(const char *filename, DFA * dfa);
int parser_header_line(char *line, DFA * dfa);
int parser_transition_file(char *line, DFA * dfa);
int add_transition(DFA * dfa, int from, char symbol, int to);
void trim(char *s);

#endif
