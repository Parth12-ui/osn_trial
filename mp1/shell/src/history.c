#include "history.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_HISTORY 100

static char* history_list[MAX_HISTORY];
static int history_count = 0;

void add_to_history(const char* command) {
    if (history_count > 0 && strcmp(history_list[history_count - 1], command) == 0) {
        return; // Don't add duplicate consecutive commands
    }
    if (history_count < MAX_HISTORY) {
        history_list[history_count++] = strdup(command);
    }
}

void handle_log() {
    for (int i = 0; i < history_count; i++) {
        printf("%s\n", history_list[i]);
    }
}

void clear_history() {
    for (int i = 0; i < history_count; i++) {
        free(history_list[i]);
    }
    history_count = 0;
}