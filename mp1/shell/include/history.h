#ifndef HISTORY_H
#define HISTORY_H

#include "functions.h"

void add_to_history(const char* command);
void handle_log();
void clear_history();

#endif // HISTORY_H