#include "my_lib.h"
#include "dfa.h"
#include "my_fun.h"

int main()
{
    char editor[32];
    DFA my_dfa;

    printf("Enter your editor -> ");
    scanf("%31s", editor);
    getchar();

    // Create 'input.dfa' 
    int fd = open("input.dfa", O_RDWR | O_CREAT, 0644);
    if (fd != -1)
        close(fd);

    printf("Waiting to open 'input.dfa' file....\n");
    sleep(1);

    open_editor(editor, "input.dfa");
    printf("Editor closed. Reading file...\n");

    if (read_dfa_file("input.dfa", &my_dfa)) {
        printf("\n--- DFA LOADED SUCCESSFULLY ---\n");

        // Print basic DFA info
        printf("Number of States: %d\n", my_dfa.num_states);
        printf("Start State: %d\n", my_dfa.start_s);

        // Print Alphabet symbols
        printf("Alphabet (%d): ", my_dfa.alphabet_count);
        for (int i = 0; i < my_dfa.alphabet_count; i++) {
            printf("%c ", my_dfa.alphabet[i]);
        }
        printf("\n");

        // Print Final States
        printf("Final States (%d): ", my_dfa.final_count);
        for (int i = 0; i < my_dfa.final_count; i++) {
            printf("%d ", my_dfa.final_s[i]);
        }
        printf("\n");

        // Print all Transitions to verify correctness
        printf("Transitions (%d):\n", my_dfa.t_count);
        for (int i = 0; i < my_dfa.t_count; i++) {
            printf(" State %d --(%c)--> State %d\n",
                   my_dfa.transition[i].from,
                   my_dfa.transition[i].symbol, my_dfa.transition[i].to);
        }
        printf("-------------------------------\n");

    } else {
        printf("Error reading DFA file.\n");
    }

    getchar();

    return 0;
}
