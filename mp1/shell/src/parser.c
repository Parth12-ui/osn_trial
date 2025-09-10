#include "parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

// Helper function to create a new, empty command node.
static Command* create_command_node() {
    Command* cmd = (Command*)malloc(sizeof(Command));
    if (!cmd) {
        perror("malloc failed");
        exit(EXIT_FAILURE);
    }
    memset(cmd, 0, sizeof(Command)); // Initialize all fields to zero/NULL
    return cmd;
}

// Pre-processes the input string to add spaces around operators
static void preprocess_operators(char* input, char* output, int output_size) {
    int i = 0, j = 0;
    while (input[i] != '\0' && j < output_size - 1) {
        if (strchr(";|<>", input[i])) {
            if (input[i] == '>' && input[i+1] == '>') { // Handle ">>"
                if (j > 0 && !isspace(output[j-1])) output[j++] = ' ';
                output[j++] = '>';
                output[j++] = '>';
                if (j < output_size - 1) output[j++] = ' ';
                i += 2;
            } else {
                if (j > 0 && !isspace(output[j-1])) output[j++] = ' ';
                output[j++] = input[i];
                if (j < output_size - 1) output[j++] = ' ';
                i++;
            }
        } else {
            output[j++] = input[i++];
        }
    }
    output[j] = '\0';
}


ParsedInput parse_input(char* input) {
    ParsedInput parsed_input = {NULL, 0};
    char* tokens[256];
    int token_count = 0;

    char preprocessed_input[4097 * 2]; // Extra space for added spaces
    preprocess_operators(input, preprocessed_input, sizeof(preprocessed_input));

    char* token = strtok(preprocessed_input, " \t\n\r");
    while (token != NULL) {
        tokens[token_count++] = token;
        token = strtok(NULL, " \t\n\r");
    }
    tokens[token_count] = NULL;

    if (token_count == 0) return parsed_input;

    // --- Build the Linked List ---
    Command* head = create_command_node();
    Command* current_cmd = head;
    parsed_input.head = head;
    parsed_input.num_commands = 1;
    int arg_count = 0;

    for (int i = 0; i < token_count; ++i) {
        char* current_token = tokens[i];
        Operator op = OP_NONE;

        if (strcmp(current_token, "|") == 0) op = OP_PIPE;
        else if (strcmp(current_token, "&&") == 0) op = OP_AND;
        else if (strcmp(current_token, "||") == 0) op = OP_OR;
        else if (strcmp(current_token, "&") == 0) op = OP_BACKGROUND;
        else if (strcmp(current_token, ";") == 0) op = OP_SEQ;

        if (op != OP_NONE) {
            if (current_cmd->name == NULL || (op == OP_BACKGROUND && i != token_count - 1)) {
                parsed_input.num_commands = -1; return parsed_input;
            }
            current_cmd->op_to_next = op;
            
            if (op != OP_BACKGROUND) {
                Command* next_cmd = create_command_node();
                current_cmd->next = next_cmd;
                current_cmd = next_cmd;
                parsed_input.num_commands++;
                arg_count = 0;
            }
        } 
        else if (strcmp(current_token, "<") == 0) {
            if (++i < token_count) current_cmd->input_redir = tokens[i];
        } 
        else if (strcmp(current_token, ">") == 0) {
            if (++i < token_count) current_cmd->output_redir = tokens[i];
        } 
        else if (strcmp(current_token, ">>") == 0) {
            if (++i < token_count) {
                current_cmd->output_redir = tokens[i];
                current_cmd->append_redir = true;
            }
        } 
        else {
            if (current_cmd->name == NULL) {
                current_cmd->name = current_token;
            }
            if (arg_count < MAX_ARGS - 1) {
                current_cmd->args[arg_count++] = current_token;
            }
        }
    }
    
    if (current_cmd->name == NULL && parsed_input.num_commands > 1) {
        parsed_input.num_commands = -1;
    }

    return parsed_input;
}

// Free the entire linked list of commands.
void free_parsed_input(ParsedInput* parsed_input) {
    Command* current = parsed_input->head;
    while (current != NULL) {
        Command* next = current->next;
        free(current);
        current = next;
    }
    parsed_input->head = NULL;
}