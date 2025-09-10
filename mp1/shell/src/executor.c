#include "executor.h"
#include "jobs.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <string.h>
#include <stdbool.h>
#include <signal.h>

extern pid_t g_foreground_pgid;

static void handle_redirection(Command* cmd) {
    if (cmd->input_redir) {
        int fd_in = open(cmd->input_redir, O_RDONLY);
        if (fd_in == -1) {
            fprintf(stderr, "No such file or directory: %s\n", cmd->input_redir);
            exit(EXIT_FAILURE);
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
            exit(EXIT_FAILURE);
        }
        dup2(fd_out, STDOUT_FILENO);
        close(fd_out);
    }
}

// New unified function to execute single commands or pipe chains
void execute_command_chain(Command* cmd_head) {
    if (!cmd_head) return;

    int prev_read = -1;
    Command* current_cmd = cmd_head;
    pid_t pgid = 0;
    
    // Fork all commands in the chain
    while (current_cmd) {
        int pipe_fds[2];
        if (current_cmd->op_to_next == OP_PIPE) {
            if (pipe(pipe_fds) == -1) {
                perror("pipe failed");
                return;
            }
        }

        pid_t pid = fork();
        if (pid == -1) {
            perror("fork failed");
            return;
        }

        if (pid == 0) { // Child Process
            if (pgid == 0) {
                pgid = getpid();
            }
            setpgid(0, pgid);

            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);

            if (prev_read != -1) {
                dup2(prev_read, STDIN_FILENO);
                close(prev_read);
            }
            if (current_cmd->op_to_next == OP_PIPE) {
                close(pipe_fds[0]);
                dup2(pipe_fds[1], STDOUT_FILENO);
                close(pipe_fds[1]);
            }

            handle_redirection(current_cmd);
            execvp(current_cmd->name, current_cmd->args);
            fprintf(stderr, "Command not found!\n");
            exit(EXIT_FAILURE);

        } 
        else { // Parent Process
            if (pgid == 0) {
                pgid = pid;
            }
            setpgid(pid, pgid);
            
            if (prev_read != -1) {
                close(prev_read);
            }
            if (current_cmd->op_to_next == OP_PIPE) {
                close(pipe_fds[1]);
                prev_read = pipe_fds[0];
            } 
            else {
                prev_read = -1;
            }
            
            if (current_cmd->op_to_next == OP_BACKGROUND) {
                add_job(pgid, current_cmd->name);
                break; // Exit the loop for background jobs
            }

            current_cmd = current_cmd->next;
        }
    }

    // Parent waits for the foreground process group to finish
    if (cmd_head->op_to_next != OP_BACKGROUND) {
        g_foreground_pgid = pgid;
        tcsetpgrp(STDIN_FILENO, pgid);

        int status;
        waitpid(pgid, &status, WUNTRACED);
        
        tcsetpgrp(STDIN_FILENO, getpgrp());
        g_foreground_pgid = 0;
    }
}