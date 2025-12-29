#ifndef MY_FUN_H
#define MY_FUN_H

#include "dfa.h"

void open_editor(const char *editor, const char *file);
int read_dfa_file(const char *filename, DFA * dfa);
void minimize_dfa(DFA *original, DFA *minimized);
void print_dfa(DFA *dfa, const char *title);
void trim(char *s);

#endif
