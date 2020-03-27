#include <stdio.h> // fgets, fprintf, fflush
#include <stdlib.h> // EXIT_SUCCESS, getenv, putenv, setenv
#include <string.h> // strlen, strncpy
#include <sys/types.h> // pid_t
#include <unistd.h> // fork
#include <stdlib.h> // exit
#include <sys/wait.h> //waitpid
#include <dirent.h> // opendir
#include <regex.h>
const int ARG_MAX = 2097152;

void ownsh_init(void);
void ownsh_loop(void);
int execute_command(char *s, int n);
void split_string(char *s, char ***result);
char* program_pathfinder(char *name);
char** path_get_dirs(char *path);

int main(int argc, char **argv) {

    ownsh_init();
    
    ownsh_loop();

    return EXIT_SUCCESS;
}

void ownsh_loop(void) {
    char s[ARG_MAX];
    while (1) {
        fprintf(stdout, "\033[32;1mownsh$\033[0m ");
        fflush(stdout);
        if (fgets(s, ARG_MAX, stdin) != NULL) {
            execute_command(s, strlen(s));
        }
    }
}

int execute_command(char *s, int n) {
    char *command = NULL;
    char **args = NULL;
    char *const env[] = {NULL};
    int exitcode = 0;
    char **farg; // for cleanup

    split_string(s, &args);
    if (args == NULL) {
        return -1;
    }
    if (args[0] == NULL) {
        exitcode = -1;
        goto cleanup;
    }
    command = program_pathfinder(args[0]);

    pid_t pid = fork();
    if (pid == -1) {
        exitcode = 0; // read errno
        goto cleanup;
    }
    if (pid == 0) { // child process
        int exitcode = execve(command, args, env);
        exit(exitcode);
    }

    waitpid(pid,  NULL, 0);

cleanup:
    free(command);
    farg = args;
    if (farg == NULL) return exitcode;
    while(*farg) {
        free(*farg);
        farg++;
    }
    free(args);
    return exitcode;
}

void split_string(char *s, char ***result) {
    if (*result != NULL) {
        return; // or maybe free?
    }
    size_t parts = 0;
    char lastchar = ' ';
    size_t pos = 0;
    char inquoutes=0;
    while (s[pos] != '\0') {
        switch (s[pos]) {
        case ' ':
        case '\t':
        case '\n':
            if (lastchar == '\\') {
                lastchar = '.';
                break; 
            }
            lastchar = s[pos];
            break;
        case '"':
        case '\'':
            if (!inquoutes
                && (lastchar == ' ' || lastchar == '\t' || lastchar == '\n')) {
                parts++;
                inquoutes=s[pos];
                lastchar='"';
            } else if (s[pos] == inquoutes && lastchar != '\\') {
                inquoutes=0;
            }
            break; 
        default:
            if (!inquoutes
                && (lastchar == ' ' || lastchar == '\t' || lastchar == '\n')) {
                parts++;
            }
            lastchar = s[pos];
        }
        pos++;
    }
    if (inquoutes)  {
        fprintf(stderr, "Unterminated %c\n", inquoutes);
        return;
    }
    *result = (char**)malloc((parts+1)*sizeof(char*));

    lastchar = ' ';
    pos = 0;
    size_t spos = 0;
    for (size_t i = 0; i < parts; ++i) {
        while (s[pos] != '\0') {
            if (s[pos] != ' ' && s[pos] != '\t' && s[pos] != '\n')
                break;
            pos++;
        }
        spos = pos;
        if (s[pos] == '"' || s[pos] == '\'') {
            lastchar=' ';
            inquoutes = s[pos];
            spos++; pos++;
            while (s[pos] != inquoutes || lastchar == '\\') {
                lastchar=s[pos];
                pos++;
            }
            size_t len = pos - spos;
            (*result)[i] = (char*)malloc((len+1)*sizeof(char));
            strncpy((*result)[i], s+spos, len);
            (*result)[i][len] = '\0';
            pos++;
            continue;
        }
        while (s[pos] != '\0') {
            if (s[pos] != ' ' && s[pos] != '\t' && s[pos] != '\n'
                || lastchar == '\\') {
                lastchar = s[pos];
                pos++;
                continue;
            }
            break;
        }
        size_t len = pos - spos;
        (*result)[i] = (char*)malloc((len+1)*sizeof(char));
        strncpy((*result)[i], s+spos, len);
        (*result)[i][len] = '\0';
    }
    (*result)[parts] = NULL;
}

void ownsh_init() {

}


char* program_pathfinder(char *name) {
    char *progpath = NULL;
    char *path = getenv("PATH");
    if (path == NULL) goto notfound;
    if (strchr(name, '/') != NULL) goto notfound;
    char **dirpaths = path_get_dirs(path);
    char **dirpath;
    if (dirpaths == NULL) goto notfound;

    dirpath = dirpaths;
    while (*dirpath != NULL) {
        DIR *dir = opendir(*dirpath);
        if (dir == NULL) {
            dirpath++;
            continue;
        }
        struct dirent *d;
        while (d = readdir(dir)) {
            if(progpath) continue;
            if (strcmp(d->d_name, name)) continue;
            size_t len = strlen(name) + strlen(*dirpath);
            if ((*dirpath)[strlen(*dirpath)-1] != '/')
                len++;
            progpath = (char*)malloc(sizeof(char) * (len+1));
            strcpy(progpath, *dirpath);
            len = strlen(*dirpath);
            if ((*dirpath)[strlen(*dirpath)-1] != '/') {
                progpath[len]='/';
                len++;
            }
            strcpy(progpath+len,name);
        }
        if (progpath) goto exit;
        dirpath++;
    }
exit:
    dirpath = dirpaths;
    while (*dirpath) {
        free(*dirpath);
        dirpath++;
    }
    free(dirpaths);
    if (progpath) return progpath;

notfound:
    progpath = (char*)malloc(sizeof(char) * (strlen(name) + 1));
    strcpy(progpath, name);
    return progpath;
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
