#include "../include/ownsh_internal_cmds.h"

extern const ownshcmd const ownsh_command_set[] = { 
    {"exit", *ownsh_cmd_exit},
    {"cd", *ownsh_cmd_cd}
};

void ownsh_cmd_exit(int argc, char **argv) {

}

void ownsh_cmd_cd(int argc, char **argv) {

}
