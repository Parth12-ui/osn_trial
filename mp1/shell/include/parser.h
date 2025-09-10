#ifndef PARSER_H
#define PARSER_H

#include <stdbool.h>

#define MAX_ARGS 16

// Enum for operators that connect commands.
typedef enum {
    OP_NONE, OP_PIPE, OP_AND, OP_OR, OP_BACKGROUND, OP_SEQ
} Operator;

// Command is now a node in a linked list.
typedef struct Command {
    char* name;
    char* args[MAX_ARGS];
    char* input_redir;
    char* output_redir;
    bool  append_redir;

    Operator op_to_next;        // Operator connecting this command to the next
    struct Command* next;       // Pointer to the next command in the list
} Command;

// ParsedInput now just points to the head of the command list.
typedef struct {
    Command* head;               // The first command in the list
    int num_commands;            // Total number of commands found
} ParsedInput;

ParsedInput parse_input(char* input);
void free_parsed_input(ParsedInput* parsed_input);

#endif // PARSER_H