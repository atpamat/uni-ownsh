#ifndef OWNSH_H
#define OWNSH_H

void ownsh_init(void);
void ownsh_loop(void);
int execute_command(char *s, int n);
//void split_string(char *s, char ***result);
char* program_pathfinder(char *name);

#endif // OWNSH_H
