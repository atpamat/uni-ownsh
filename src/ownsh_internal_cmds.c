#include "../include/ownsh_internal_cmds.h"
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>

const ownshcmd const ownsh_command_set[] = { 
    {"exit", *ownsh_cmd_exit},
    {"cd", *ownsh_cmd_cd}
};

void ownsh_cmd_exit(char **argv) {
    exit(0);
}

void ownsh_cmd_cd(char **argv) {
    char *dst = argv[1];
    if (dst == NULL)
        dst = getenv("HOME");
    if (dst == NULL) {
        fprintf(stderr, "Unspecified destination\n");
        return;
    }
    if (chdir(dst)) {
        perror("ownsh");
    }
}

ownshcmdf ownsh_get_cmd_by_name(char *name) {
    size_t cmdl = sizeof(ownsh_command_set)/sizeof(ownshcmd);
    for (int i = 0; i < cmdl; ++i) {
        if (strcmp(name, ownsh_command_set[i].name)) continue;
        return ownsh_command_set[i].cmd;
    }
    return NULL;
}
