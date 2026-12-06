#include "exec.h"

#include <stdlib.h> // for malloc, realloc, and free
#include <unistd.h> // for fork

/*
 * Initialize execution engine attributes for shell
 *
 * Keeps our own copy of the environment string, since the caller's may not
 * outlive the shell loop that hands it to execve.
 */
void exec_init(char *environment) {
    long len = 0;
    while (environment[len] != '\0') {
        len++;
    }
    env = malloc(len + 1);
    if (env == NULL) {
        return;
    }
    // copy through <= len so the terminator comes along
    for (long i = 0; i <= len; i++) {
        env[i] = environment[i];
    }
}

/*
 * Clean up the attributes from execution
 */
void exec_cleanup() {
    // prevent double-freeing, free only if not NULL, then set to NULL
    if (env != NULL) {
        free(env);
        env = NULL;
    }
}

/*
 * Takes a command and arguments array as input and executes the command in
 * a child process created by the function.
 *
 * Note that execve does no PATH lookup, so command must be an absolute path
 * (e.g. "/bin/ls" rather than "ls").
 *
 * @param command: the binary executable to run
 * @param argv: the arguments to the command to run
 * @returns: the pid_t of the child process created on success, else error code
 */
pid_t execute_process(const char *command, char **argv) {
    // fork a child process to run command
    pid_t pid = fork();
    if (pid == 0) {
        // in the child: replace this process with the command
        char *envp[] = {env, NULL};
        execve(command, argv, envp);
        _exit(1);
    }
    else if (pid < 0) {
        // if fork failed
        return -1;
    }
    // back to parent to handle the return
    return pid;
}

