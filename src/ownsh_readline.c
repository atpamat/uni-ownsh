#include "../include/ownsh_readline.h"
#include "../include/ownsh_internal_cmds.h"
#include "../include/ownsh_util.h"
#include <stdio.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <stdlib.h>
#include <dirent.h>
extern char* xmalloc PARAMS((size_t));
char** ownsh_completion PARAMS((const char *, int, int));

extern const ownshcmd const ownsh_command_set[2];

const int COMPLETION_BUFF = 80;

void ownsh_readline_init() {
    rl_attempted_completion_function = ownsh_completion;
}

char** ownsh_completion(const char *text, int start, int end) {
    size_t len = strlen(text);
    char **matches = (char**)NULL;
    int mi = 0;
    int mn = 0;
    matches = rl_completion_matches(text, *rl_filename_completion_function);
    if (matches != NULL) {
        while (matches[mn]) {
            mn++;
        }
        mi = mn;
        mn = COMPLETION_BUFF;
        matches = (char**)realloc(matches, (mn) * sizeof(char*));
        if (mi == 1) {
            matches[1] = matches[0];
            matches[0] = dupstr("");
            mi++;
        }
    } else {
        mn = COMPLETION_BUFF;
        matches = (char**)malloc(mn * sizeof(char*));
        mi = 1;
        matches[0] = dupstr("");
    }

    size_t cmdl = sizeof(ownsh_command_set)/sizeof(ownshcmd);
    for (int i = 0; i < cmdl; ++i) {
        if (strncmp(ownsh_command_set[i].name, text, len)) 
            continue;
        if (mi == mn) {
            mn += COMPLETION_BUFF;
            matches = (char**)realloc(matches, (mn) * sizeof(char*));
        }
        matches[mi] = dupstr(ownsh_command_set[i].name);
        mi++;
    }

    char *path = getenv("PATH");
    if (path == NULL) goto exit;
    char **dirpaths = path_get_dirs(path);
    char **dirpath = dirpaths;
    if (dirpaths == NULL) goto exit;
    while (*dirpath) {
        DIR *dir = opendir(*dirpath);
        if (dir == NULL)
            goto freedir;
        struct dirent *d;
        while (d = readdir(dir)) {
            if (strncmp(d->d_name, text, len)) continue;
            if (mi == mn) {
                mn += COMPLETION_BUFF;
                matches = (char**)realloc(matches, (mn) * sizeof(char*));
            }
            matches[mi] = dupstr(d->d_name);
            mi++;
        }
    freedir:
        free(*dirpath);
        dirpath++;
    }
    free(dirpaths);

exit:
    if (mi == 1) {
        mi--;
    }
    if (mi == 2) {
        matches[0] = matches[1];
        mi--;
    }
    if (mi == 0) {
        free(matches[0]);
        free(matches);
        matches = (char**)NULL;
    } else {
        matches = (char**)realloc(matches, (mi+1) * sizeof(char*));
        matches[mi] = NULL;
    }
    return matches;
}

char* ownsh_readline() {
    char *line = readline("\033[32;1mownsh$\033[0m ");
    if (line && *line)
        add_history(line);
    return line;
}

