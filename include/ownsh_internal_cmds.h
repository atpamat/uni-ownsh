#ifndef OWNSH_INTERNAL_CMDS_H
#define OWNSH_INTERNAL_CMDS_H

typedef struct {
    char *name;
    void (*cmd)(int argc, char **argv);
} ownshcmd;

void ownsh_cmd_exit(int argc, char **argv);
void ownsh_cmd_cd(int argc, char **argv);

const ownshcmd const ownsh_command_set[]; 

#endif // OWNSH_INTERNAL_CMDS_H
