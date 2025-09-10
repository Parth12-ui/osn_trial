#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "parser.h"

// Executes external commands, including pipes and redirections
void execute_command_chain(Command* cmd_head);

#endif // EXECUTOR_H