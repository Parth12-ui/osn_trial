#include "functions.h"
#include "jobs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <dirent.h>
#include <stdbool.h>
#include <signal.h>
#include <errno.h>
#include <fcntl.h>

extern pid_t g_foreground_pgid;

static char previous_cwd[PATH_MAX + 1] = {0};
static bool previous_cwd_set = false;

static void update_previous_cwd(const char* new_path) {
    if (strcmp(new_path, previous_cwd) != 0) {
        strcpy(previous_cwd, new_path);
        previous_cwd_set = true;
    }
}

void handle_hop(Command* command) {
    char current_cwd[PATH_MAX + 1];
    getcwd(current_cwd, sizeof(current_cwd));

    if (command->args[1] == NULL) {
        update_previous_cwd(current_cwd);
        if (chdir(home_directory) != 0) {
            fprintf(stderr, "No such directory!\n");
        }
        return;
    }

    for (int i = 1; command->args[i] != NULL; i++) {
        const char* arg = command->args[i];
        getcwd(current_cwd, sizeof(current_cwd));

        if (strcmp(arg, "~") == 0) {
            update_previous_cwd(current_cwd);
            if (chdir(home_directory) != 0) {
                fprintf(stderr, "No such directory!\n");
            }
        } 
        else if (strcmp(arg, ".") == 0) {}
        else if (strcmp(arg, "..") == 0) {
            update_previous_cwd(current_cwd);
            if (chdir("..") != 0) fprintf(stderr, "No such directory!\n");
        } 
        else if (strcmp(arg, "-") == 0) {
            if (previous_cwd_set) {
                char temp_cwd[PATH_MAX + 1];
                strcpy(temp_cwd, current_cwd);
                if (chdir(previous_cwd) == 0) {
                    update_previous_cwd(temp_cwd);
                } 
                else {
                    fprintf(stderr, "No such directory!\n");
                }
            }
        } 
        else {
            update_previous_cwd(current_cwd);
            if (chdir(arg) != 0) {
                fprintf(stderr, "No such directory!\n");
                chdir(current_cwd);
            }
        }
    }
}

static int compare_strings(const void* a, const void* b) {
    return strcasecmp(*(const char**)a, *(const char**)b);
}

void handle_reveal(Command* command) {
    bool show_all = false;
    bool line_by_line = false;
    
    const char* path_arg = ".";
    int path_arg_count = 0;
    bool path_is_set = false;

    for (int i = 1; command->args[i] != NULL; i++) {
        const char* arg = command->args[i];
        
        if (strcmp(arg, "-") == 0) {
            if (path_is_set) {
                path_arg_count++;
            } 
            else {
                if (previous_cwd_set) {
                    path_arg = previous_cwd;
                } else {
                    fprintf(stderr, "No such directory!\n");
                    return;
                }
                path_arg_count++;
                path_is_set = true;
            }
        }

        else if (arg[0] == '-' && strlen(arg) > 0) {
            for (int j = 1; arg[j] != '\0'; j++) {
                if (arg[j] == 'l') line_by_line = true;
                else if (arg[j] == 'a') show_all = true;
                else {
                    fprintf(stderr, "reveal: Invalid Syntax!\n");
                    return;
                }
            }
        }
        
        else {
            if (path_is_set) {
                 path_arg_count++;
            } 
            else {
                path_arg = arg;
                path_arg_count++;
                path_is_set = true;
            }
        }
    }

    if (path_arg_count > 1) {
        fprintf(stderr, "reveal: Invalid Syntax!\n");
        return;
    }

    char final_path[PATH_MAX + 1];
    if (path_arg[0] == '~'){
        sprintf(final_path, "%s%s", home_directory, path_arg+1);
    }
    else strcpy(final_path, path_arg);

    DIR *d = opendir(path_arg);
    if (d == NULL) {
        fprintf(stderr, "No such directory!\n");
        return;
    }

    char* entries[1024];
    int count = 0;
    struct dirent *dir;
    while ((dir = readdir(d)) != NULL) {
        if (!show_all && dir->d_name[0] == '.') continue;
        entries[count++] = strdup(dir->d_name);
    }
    closedir(d);

    qsort(entries, count, sizeof(char*), compare_strings);

    for (int i = 0; i < count; i++) {
        printf("%s", entries[i]);
        if (line_by_line) printf("\n");
        else printf("  ");
        free(entries[i]);
    }
    if (!line_by_line && count > 0) printf("\n");
}

void handle_ping(Command* command) {
    if (command->args[1] == NULL || command->args[2] == NULL || command->args[3] != NULL) {
        fprintf(stderr, "ping: Invalid Syntax!\n");
        return;
    }

    pid_t pid = atoi(command->args[1]);
    int original_signal = atoi(command->args[2]);
    int actual_signal = original_signal % 32;

    if (kill(pid, actual_signal) == -1) {
        if (errno == ESRCH) {
            printf("No such process found\n");
        } else {
            perror("ping failed");
        }
    } else {
        printf("Sent signal %d to process pid %d\n", original_signal, pid);
    }
}

void handle_fg(Command* command) {
    if (command->args[1] == NULL) {
        fprintf(stderr, "fg: Invalid Syntax!\n");
        return;
    }
    int jid = atoi(command->args[1]);
    Job* job = find_job_by_id(jid);

    if (!job) {
        printf("No such job\n");
        return;
    }

    g_foreground_pgid = job->pgid;
    tcsetpgrp(STDIN_FILENO, job->pgid);

    if (job->state == JOB_STOPPED) {
        kill(-(job->pgid), SIGCONT);
    }

    int status;
    waitpid(-(job->pgid), &status, WUNTRACED);

    tcsetpgrp(STDIN_FILENO, getpgrp());
    g_foreground_pgid = 0;
}

void handle_bg(Command* command) {
    if (command->args[1] == NULL) {
        fprintf(stderr, "bg: Invalid Syntax!\n");
        return;
    }
    int jid = atoi(command->args[1]);
    Job* job = find_job_by_id(jid);

    if (!job) {
        printf("No such job\n");
        return;
    }

    if (job->state == JOB_RUNNING) {
        printf("Job already running\n");
        return;
    }

    kill(-(job->pgid), SIGCONT);
    job->state = JOB_RUNNING;
    printf("[%d] %s &\n", job->jid, job->name);
}

void handle_builtin_redirection(Command* cmd, int* original_stdin, int* original_stdout) {
    *original_stdin = dup(STDIN_FILENO);
    *original_stdout = dup(STDOUT_FILENO);

    if (cmd->input_redir) {
        int fd_in = open(cmd->input_redir, O_RDONLY);
        if (fd_in == -1) {
            printf("Unable to create file for reading\n");
            return;
        }
        dup2(fd_in, STDIN_FILENO);
        close(fd_in);
    }
    if (cmd->output_redir) {
        int flags;
        if (cmd->append_redir) {
            flags = O_WRONLY | O_CREAT | O_APPEND;
        } else {
            flags = O_WRONLY | O_CREAT | O_TRUNC;
        }
        int fd_out = open(cmd->output_redir, flags, 0644);
        if (fd_out == -1) {
            printf("Unable to create file for writing\n");
            return;
        }
        dup2(fd_out, STDOUT_FILENO);
        close(fd_out);
    }
}

void restore_redirection(int original_stdin, int original_stdout) {
    dup2(original_stdin, STDIN_FILENO);
    dup2(original_stdout, STDOUT_FILENO);
    close(original_stdin);
    close(original_stdout);
}

