#include "../include/ownsh_util.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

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

char** substrchr(const char *s, const char c) {
    char** substrs = NULL;
    size_t pos = 0;
    size_t n = 1;
    while (s[pos] != '\0') {
        if (s[pos] == c) n++;
        pos++;
    }
    substrs = (char**)malloc(sizeof(char*) * n);
    n = 0;
    pos = 0;
    while (s[pos] != '\0') {
        size_t spos = pos;
        while (s[pos] != '\0' && s[pos] != c) {
            pos++;
        }
        size_t len = pos - spos;
        substrs[n] = (char*)malloc(sizeof(char) * (len+1));
        strncpy(substrs[n], s+spos, len);
        substrs[n][len] = '\0';
        s++;
    }
    substrs[n] = NULL;
    return substrs;
}

int ownsh_match_path(const char *pattern, glob_t *globs) {
    int flags = GLOB_MARK | GLOB_NOSORT | GLOB_PERIOD | GLOB_BRACE
        | GLOB_TILDE;
    return glob(pattern, flags, NULL, globs);
}

char** ownsh_arg_splitter(char *s, stream_rdr *sin, stream_rdr *sout
, stream_rdr *serr) {
    char **args = (char**)NULL;
    const int ARG_BUFF = 40;
    const int STR_BUFF = 200;

    int argn = ARG_BUFF;
    int argc = 0;
    args = (char**) malloc(argn * sizeof(char*));
    int pos = 0;
    char inquotes=0;
    stream_rdr *writetostream = NULL;
    int stream_mode = OSTR_NONE;
    while (s[pos] != '\0') {
        while (s[pos] != '\0'
            && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n')) {
            pos++;
        }
        if (s[pos] == '\0')
            break;

        if (s[pos] == '>' || s[pos] == '<') {
            stream_mode = OSTR_OVERWRITE;
            if (pos > 0 && s[pos] == '>') {
                if ((s[pos-1] == '1' || s[pos-1] == '2')
                    && (pos == 1 || s[pos-2] == ' ' || s[pos-2] == '\t'
                    || s[pos-2] == 'n')) {
                    if (s[pos-1] == '1')
                        writetostream = sout;
                    else
                        writetostream = serr;
                } else if (s[pos] == '>') {
                    writetostream = sout;
                }
            } else if (s[pos] == '>') {
                writetostream = sout;
            }
            if (s[pos] == '<')
                writetostream = sin;
            if (s[pos+1] == s[pos]) {
                stream_mode = OSTR_APPEND;
                pos++;
            }
            pos++;
            continue;
        }

        if (argc == argn) {
            argn += ARG_BUFF;
            args = (char**) realloc(args, argn * sizeof(char*));
        }

        int n = STR_BUFF;
        int len = 0;
        char escape = 0;
        args[argc] = (char*) malloc(n * sizeof(char));
        while (s[pos] != '\0') {
            if (!escape && !inquotes
                && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n')) {
                break;
            }
            char stringended = 0;
            switch (s[pos]) {
            case ' ':
            case '\t':
            case '\n':
                if (!escape && !inquotes){
                    stringended = 1;
                    break;
                }
                if (len == n) {
                    n += STR_BUFF;
                    args[argc] = (char*) realloc(args[argc], n*sizeof(char));
                }
                args[argc][len] = s[pos];
                len++;
                if (escape)
                    escape = 0;
                break;
            case 'n':
            case 't':
                if (len == n) {
                    n += STR_BUFF;
                    args[argc] = (char*) realloc(args[argc], n*sizeof(char));
                }
                if (escape) {
                    if (s[pos] == 'n')
                        args[argc][len] = '\n';
                    else if (s[pos] == 't')
                        args[argc][len] = '\t';
                    escape = 0;
                } else {
                    args[argc][len] = s[pos];
                }
                len++;
                break;
            case '"':
            case '\'':
                if (!escape && inquotes == s[pos]) {
                    inquotes = 0;
                    break;
                }
                if (!escape && !inquotes) {
                    inquotes = s[pos];
                    break;
                }
            case '*':
            case '[':
            case ']':
            case '\\':
                if (s[pos] == '\\' && !inquotes && !escape) {
                    escape = 1;
                    break;
                }
                if ((s[pos] == '[' || s[pos] == '*' || s[pos] == ']')
                    && (inquotes || escape) 
                    || s[pos] == '\\' && inquotes) {
                    if (len == n) {
                        n += STR_BUFF;
                        args[argc] = (char*) realloc(args[argc], n*sizeof(char));
                    }
                    args[argc][len] = '\\';
                    len++;
                }
            case '>':
            case '<':
                if (!inquotes && !escape
                    && (s[pos] == '>' || s[pos] == '<')) {
                    //pos--;
                    stringended=1;
                    break;
                }
            default:
                if (escape) {
                    escape = 0;
                }
                if (len == n) {
                    n += STR_BUFF;
                    args[argc] = (char*) realloc(args[argc], n*sizeof(char));
                }
                args[argc][len] = s[pos];
                len++;
            }
            if (stringended) break;
            pos++;
        }
        args[argc][len] = '\0';
        glob_t* globs= (glob_t*)malloc(sizeof(glob_t));
        int res = ownsh_match_path(args[argc], globs);
        if (writetostream != NULL) {
            printf("streamredir %s\n", args[argc]);
            if (!res) {
                free(args[argc]);
                for (int i = 0; i < globs->gl_pathc; ++i) {
                    add_redirect_to_stream(writetostream, globs->gl_pathv[i]
                    , stream_mode);
                }
                globfree(globs);
            } else {
                args[argc][len] = '\0';
                add_redirect_to_stream(writetostream, args[argc] , stream_mode);
                free(args[argc]);
                args[argc] = NULL;
            }
            writetostream = NULL;
            continue;
        }
        if (!res) {
            free(args[argc]);
            for (int i = 0; i < globs->gl_pathc; ++i) {
                if (argc == argn) {
                    argn += ARG_BUFF;
                    args = (char**) realloc(args, argn * sizeof(char*));
                }
                args[argc] = dupstr(globs->gl_pathv[i]);        
                argc++;
            }
            globfree(globs);
        } else {
            args[argc] = (char*) realloc(args[argc], (len+1)*sizeof(char));
            args[argc][len] = '\0';
            argc++;
        }
    }
    //if (inquotes) handle unterminated quoutes
    if (argc == 0) {
        free (args);
        return NULL;
    }
    args = (char**) realloc(args, (argc+1)*sizeof(char*));
    args[argc] = NULL;
    return args;
}

stream_rdr init_stream_redirect() {
    stream_rdr stream = (stream_rdr)malloc(sizeof(stream_rdr_st));
    stream->fdc = 0;
    stream->fdn = 1;
    stream->fds = (char**)malloc(sizeof(char*));
    stream->fds[0] = NULL;
    stream->modes = (int*)malloc(sizeof(int));
    stream->modes[0] = OSTR_NONE;
    return stream;
}

void add_redirect_to_stream(stream_rdr* streamp, char* fd, int mode) {
    if (streamp == NULL || *streamp == NULL) return;
    int *fdn = &((*streamp)->fdn);
    int *fdc = &((*streamp)->fdc);
    char** fds = (*streamp)->fds;
    int* modes = (*streamp)->modes;
    if (*fdn == *fdc + 1) {
        (*streamp)->fdn += 10;
        (*streamp)->fds = (char**)realloc(fds, (*fdn+10) * sizeof(char*));
        (*streamp)->modes = (int*)realloc(modes, (*fdn+10) * sizeof(int));
    }
    (*streamp)->modes[*fdc] = mode;
    (*streamp)->fds[*fdc] = dupstr(fd);
    (*streamp)->fdc++;
    (*streamp)->fds[*fdc+1] = NULL;
    (*streamp)->modes[*fdc+1] = OSTR_NONE;
}
