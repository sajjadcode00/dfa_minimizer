#include "my_lib.h"
#include "dfa.h"
#include "my_fun.h"

int main()
{
    char editor[32];
    DFA my_dfa;       
    DFA min_dfa;      

    printf("Enter your editor (e.g., nano, vim, code) -> ");
    if (scanf("%31s", editor) != 1) return 1;
    getchar(); 

    int fd = open("input.dfa", O_RDWR | O_CREAT, 0644);
    if (fd != -1) close(fd);

    printf("Opening 'input.dfa' with %s...\n", editor);
    sleep(1);

    open_editor(editor, "input.dfa");
    printf("Editor closed. Processing file...\n");

    if (read_dfa_file("input.dfa", &my_dfa)) {
        
        print_dfa(&my_dfa, "ORIGINAL DFA");

        printf("Minimizing DFA...\n");
        minimize_dfa(&my_dfa, &min_dfa);

        print_dfa(&min_dfa, "MINIMIZED DFA");

    } else {
        printf("Error: Could not read valid DFA from input.dfa\n");
    }

    printf("Press Enter to exit...");
    getchar(); 

    return 0;
}
