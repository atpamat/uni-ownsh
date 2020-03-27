#ifndef OWNSH_UTIL_H
#define OWNSH_UTIL_H

#include <glob.h>

enum {
    OSTR_APPEND = 0,
    OSTR_OVERWRITE = 1,
    OSTR_NONE
};
typedef struct {
    char **fds;
    int *modes;
    int fdc;
    int fdn;
} stream_rdr_st, *stream_rdr;

char* dupstr(char *s);
/*** path_get_dirs 
returns null terminated list of substrings divided by :
caller is responsible for freeing memory
***/
char** path_get_dirs(char *path);
char** substrchr(const char *s, const char c);
int ownsh_match_path(const char *pattern, glob_t *globs);
char** ownsh_arg_splitter(char *s, stream_rdr*, stream_rdr*, stream_rdr*);
stream_rdr init_stream_redirect();
void add_redirect_to_stream(stream_rdr* stream, char* fd, int mode);

#endif // OWNSH_UTIL_H
