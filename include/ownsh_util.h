#ifndef OWNSH_UTIL_H
#define OWNSH_UTIL_H

#include <glob.h>

char* dupstr(char *s);
/*** path_get_dirs 
returns null terminated list of substrings divided by :
caller is responsible for freeing memory
***/
char** path_get_dirs(char *path);
char** substrchr(const char *s, const char c);
int ownsh_match_path(const char *pattern, glob_t *globs);
char** ownsh_arg_splitter(char *s);

#endif // OWNSH_UTIL_H
