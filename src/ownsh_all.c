#include "../include/ownsh.h"
#include "../include/ownsh_readline.h"
#include "../include/ownsh_internal_cmds.h"
#include "../include/ownsh_util.h"
#include <stdio.h> // fgets, fprintf, fflush
#include <stdlib.h> // EXIT_SUCCESS, getenv, putenv, setenv
#include <string.h> // strlen, strncpy
#include <sys/types.h> // pid_t
#include <unistd.h> // fork
#include <stdlib.h> // exit
#include <sys/wait.h> //waitpid
#include <dirent.h> // opendir
#include <regex.h>
#include <glob.h>
const int ARG_MAX = 2097152;

void ownsh_loop(void) {
    char *s;
    while (1) {
        //fprintf(stdout, "\033[32;1mownsh$\033[0m ");
        //fflush(stdout);
        if ((s = ownsh_readline()) != NULL) {
        //if (fgets(s, ARG_MAX, stdin) != NULL) {
            execute_command(s, strlen(s));
            free(s);
        }
    }
}

int execute_command(char *s, int n) {
    char *command = NULL;
    char **args = NULL;
    char *const env[] = {NULL};
    int exitcode = 0;
    char **farg; // for cleanup

    stream_rdr ownstdin, ownstdout, ownstderr;
    ownstdin = init_stream_redirect();
    ownstdout = init_stream_redirect();
    ownstderr = init_stream_redirect();

    args = ownsh_arg_splitter(s, &ownstdin, &ownstdout, &ownstderr);
    if (args == NULL) {
        return -1;
    }
    for (int i = 0; args[i] != NULL; i++) {
        printf("%s\n", args[i]);
    }
    if (args[0] == NULL) {
        exitcode = -1;
        goto cleanup;
    }
    ownshcmdf cmdf = ownsh_get_cmd_by_name(args[0]);
    if (cmdf != NULL) {
        cmdf(args);
        goto cleanup;
    }
    command = program_pathfinder(args[0]);

    pid_t pid = fork();
    if (pid == -1) {
        perror("ownsh");
        goto cleanup;
    }
    if (pid == 0) { // child process
        for (int i = 0; i < ownstdin->fdc; ++i) {
            printf("test0\n");
            char *dstfile = dupstr(ownstdin->fds[i]);
            if (strcmp(dstfile, "&1") && strcmp(dstfile, "&2")) {
                freopen(ownstdin->fds[i], "r", stdin);
            } else {
                int dststr = dstfile[1] - '0';
                dup2(dststr,0);
            }
        }
        for (int i = 0; i < ownstdout->fdc; ++i) {
            char mode[2] = "w";
            char *dstfile = dupstr(ownstdout->fds[i]);
            if (strcmp(dstfile, "&0") && strcmp(dstfile, "&2")) {
                if (ownstdout->modes[i] == OSTR_APPEND) mode[0] = 'a';
                freopen(ownstdout->fds[i], mode, stdout);
            } else {
                int dststr = dstfile[1] - '0';
                dup2(1,dststr);
            }
        }
        for (int i = 0; i < ownstderr->fdc; ++i) {
            printf("test2\n");
            char mode[2] = "w";
            char *dstfile = dupstr(ownstderr->fds[i]);
            if (strcmp(dstfile, "&0") && strcmp(dstfile, "&2")) {
                if (ownstderr->modes[i] == OSTR_APPEND) mode[0] = 'a';
                freopen(ownstderr->fds[i], mode, stderr);
            } else {
                int dststr = dstfile[1] - '0';
                dup2(2,dststr);
            }
        }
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

void ownsh_init() {
    ownsh_readline_init();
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
