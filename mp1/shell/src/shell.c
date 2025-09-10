#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>
#include <string.h>
#include <stdbool.h>
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>

#include "parser.h"
#include "functions.h"
#include "executor.h"
#include "jobs.h"
#include "history.h"

char home_directory[PATH_MAX + 1];
pid_t g_foreground_pgid = 0;

void sigint_handler(int signum) {
    if (g_foreground_pgid > 0) {
        kill(-g_foreground_pgid, SIGINT);
    }
}

void sigtstp_handler(int signum) {
    if (g_foreground_pgid > 0) {
        kill(-g_foreground_pgid, SIGTSTP);
    }
}

// Function to check if a command is a built-in
static bool is_builtin(Command* cmd) {
    if (!cmd || !cmd->name) return false;
    if (strcmp(cmd->name, "exit") == 0 ||
        strcmp(cmd->name, "hop") == 0 ||
        strcmp(cmd->name, "reveal") == 0 ||
        strcmp(cmd->name, "activities") == 0 ||
        strcmp(cmd->name, "ping") == 0 ||
        strcmp(cmd->name, "fg") == 0 ||
        strcmp(cmd->name, "bg") == 0 ||
        strcmp(cmd->name, "log") == 0) {
        return true;
    }
    return false;
}

// Helper to execute a single built-in command
static void execute_builtin(Command* cmd) {
    int original_stdin = -1, original_stdout = -1;
    handle_builtin_redirection(cmd, &original_stdin, &original_stdout);

    if (strcmp(cmd->name, "exit") == 0) {
        exit(0);
    } else if (strcmp(cmd->name, "hop") == 0) {
        handle_hop(cmd);
    } else if (strcmp(cmd->name, "reveal") == 0) {
        handle_reveal(cmd);
    } else if (strcmp(cmd->name, "activities") == 0) {
        handle_activities();
    } else if (strcmp(cmd->name, "ping") == 0) {
        handle_ping(cmd);
    } else if (strcmp(cmd->name, "fg") == 0) {
        handle_fg(cmd);
    } else if (strcmp(cmd->name, "bg") == 0) {
        handle_bg(cmd);
    } else if (strcmp(cmd->name, "log") == 0) {
        handle_log();
    }
    fflush(stdout);
    restore_redirection(original_stdin, original_stdout);
}

int main() {
    getcwd(home_directory, sizeof(home_directory));

    signal(SIGINT, sigint_handler);
    signal(SIGTSTP, sigtstp_handler);
    signal(SIGTTIN, SIG_IGN);
    signal(SIGTTOU, SIG_IGN);

    char *username = getenv("USER");
    if (username == NULL) username = getenv("LOGNAME");

    char system_name[_POSIX_HOST_NAME_MAX + 1];
    gethostname(system_name, sizeof(system_name));

    while (1) {
        update_and_reap_jobs();

        char current_directory[PATH_MAX + 1];
        getcwd(current_directory, sizeof(current_directory));
        char display_path[PATH_MAX + 1];

        if (strncmp(current_directory, home_directory, strlen(home_directory)) == 0) {
            sprintf(display_path, "~%s", current_directory + strlen(home_directory));
        } 
        else {
            strcpy(display_path, current_directory);
        }

        printf("<%s@%s:%s> ", username, system_name, display_path);
        
        char input_buffer[4097];
        if (fgets(input_buffer, sizeof(input_buffer), stdin) == NULL) {
            printf("logout\n");
            break;
        }
        input_buffer[strcspn(input_buffer, "\n")] = 0;
        
        if (strlen(input_buffer) > 0) {
            add_to_history(input_buffer);
        }

        char* input_copy = strdup(input_buffer);
        ParsedInput parsed_input = parse_input(input_copy);
        
        Command* current_cmd = parsed_input.head;
        if (parsed_input.num_commands == -1) {
            printf("Invalid Syntax!\n");
        } 
        else {
            while (current_cmd != NULL) {
                if (is_builtin(current_cmd)) {
                    execute_builtin(current_cmd);
                }
                else {
                    execute_command_chain(current_cmd);
                }
                // Skip past the commands handled by the executor (e.g., pipe chains)
                while (current_cmd && current_cmd->op_to_next != OP_SEQ && current_cmd->op_to_next != OP_NONE) {
                    current_cmd = current_cmd->next;
                }
                if (current_cmd) {
                    current_cmd = current_cmd->next;
                }
            }
        }
        
        free_parsed_input(&parsed_input);
        free(input_copy);
    }

    clear_history();
    return 0;
}