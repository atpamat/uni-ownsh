#include <stdio.h> // fgets, fprintf, fflush
#include <stdlib.h> // EXIT_SUCCESS
#include <string.h> // strlen, strncpy
#include <sys/types.h> // pid_t
#include <unistd.h> // fork
#include <stdlib.h> // exit
#include <sys/wait.h> //waitpid
const int ARG_MAX = 2097152;

void ownsh_loop(void);
int execute_command(char *s, int n);
void split_string(char *s, char ***result);

int main(int argc, char **argv) {
    
    ownsh_loop();

    return EXIT_SUCCESS;
}

void ownsh_loop(void) {
    char s[ARG_MAX];
    while (1) {
        fprintf(stdout, "\033[32;1mownsh$\033[0m ");
        fflush(stdout);
        if (fgets(s, ARG_MAX, stdin) != NULL) {
            execute_command(s, strlen(s));
        }
    }
}

int execute_command(char *s, int n) {
    char *command;
    char **args;
    char *const env[] = {NULL};

    char **splitcomm = NULL;
    split_string(s, &splitcomm);
    if (splitcomm[0] == NULL) return -1;
    command = splitcomm[0];
    args = splitcomm;

    pid_t pid = fork();
    if (pid == -1) return 0; // read errno
    if (pid == 0) { // child process
        int exitcode = execve(command, args, env);
        exit(exitcode);
    }

    waitpid(pid,  NULL, 0);
    return 0;
}

void split_string(char *s, char ***result) {
    if (*result != NULL) {
        return; // or maybe free?
    }
    size_t parts = 0;
    char lastchar = ' ';
    size_t pos = 0;
    while (s[pos] != '\0') {
        switch (s[pos]) {
        case ' ':
        case '\t':
        case '\n':
            if (lastchar == '\\') {
                lastchar = '.';
                break; 
            }
            lastchar = s[pos];
            break;
        default:
            if (lastchar == ' ' || lastchar == '\t' || lastchar == '\n') {
                parts++;
            }
            lastchar = s[pos];
        }
        pos++;
    }
    *result = (char**)malloc((parts+1)*sizeof(char*));

    lastchar = ' ';
    pos = 0;
    size_t spos = 0;
    for (size_t i = 0; i < parts; ++i) {
        while (s[pos] != '\0') {
            if (s[pos] != ' ' && s[pos] != '\t' && s[pos] != '\n')
                break;
            pos++;
        }
        spos = pos;
        while (s[pos] != '\0') {
            if (s[pos] != ' ' && s[pos] != '\t' && s[pos] != '\n'
                || lastchar == '\\') {
                lastchar = s[pos];
                pos++;
                continue;
            }
            break;
        }
        size_t len = pos - spos;
        (*result)[i] = (char*)malloc((len+1)*sizeof(char));
        strncpy((*result)[i], s+spos, len);
        (*result)[i][len] = '\0';
    }
    (*result)[parts] = NULL;
}
