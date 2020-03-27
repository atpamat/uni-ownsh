#ifndef OWNSH_INTERNAL_CMDS_H
#define OWNSH_INTERNAL_CMDS_H

typedef void (*ownshcmdf)(char **argv);
typedef struct {
    char *name;
    ownshcmdf cmd;
} ownshcmd;

void ownsh_cmd_exit(char **argv);
void ownsh_cmd_cd(char **argv);
ownshcmdf ownsh_get_cmd_by_name(char *name);

const ownshcmd const ownsh_command_set[]; 

#endif // OWNSH_INTERNAL_CMDS_H
