#include "../include/ownsh_util.h"
#include <stdlib.h>
#include <string.h>

char* dupstr(char *s) {
    char *r;

    r = (char*)malloc(sizeof(char) * (strlen(s)+1));
    strcpy(r, s);
    return r;
}

char** path_get_dirs(char *path) {
    char** dirs = NULL;
    size_t pos = 0;
    size_t paths = 1;
    while (path[pos] != '\0') {
        if (path[pos] == ':') paths++;
        pos++;
    }
    dirs = (char**)malloc(sizeof(char*) * paths);
    paths = 0;
    pos = 0;
    while (path[pos] != '\0') {
        if (path[pos] != '/') {
            while (path[pos+1] != '\0' && path[pos] != ':')
                pos++;
            pos++;
            continue;
        }
        size_t spos = pos;
        while (path[pos] != '\0' && path[pos] != ':') {
            pos++;
        }
        size_t len = pos - spos;
        dirs[paths] = (char*)malloc(sizeof(char) * (len+1));
        strncpy(dirs[paths], path+spos, len);
        dirs[paths][len] = '\0';
        paths++;
    }
    dirs[paths] = NULL;
    return dirs;
}
