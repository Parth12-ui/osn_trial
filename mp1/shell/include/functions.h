#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include "parser.h"

extern char home_directory[];

// Handles the 'hop' built-in command
void handle_hop(Command* command);

// Handles the 'reveal' built-in command
void handle_reveal(Command* command);

// Handles the 'ping' built-in command
void handle_ping(Command* command);

// Handles the 'fg' built-in command
void handle_fg(Command* command);

// Handles the 'bg' built-in command
void handle_bg(Command* command);

// Helper functions for built-in redirection
void handle_builtin_redirection(Command* cmd, int* original_stdin, int* original_stdout);
void restore_redirection(int original_stdin, int original_stdout);


#endif // FUNCTIONS_H