# Compiler to use
CC = gcc

# Compiler flags:
# -Wall: Show all warnings
# -g:    Include debugging information
# -Iinclude: Tell the compiler to look for header files in the 'include' directory
CFLAGS = -Wall -g -Iinclude

# The name of the final executable
TARGET = shell.out

# List of all C source files
SRCS = src/shell.c \
       src/parser.c \
       src/functions.c \
       src/executor.c \
       src/jobs.c \
       src/history.c

# Automatically generate the list of object files (.o) from the source files
OBJS = $(SRCS:.c=.o)


# --- TARGETS ---
all: $(TARGET)

# Rule to link all object files into the final executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

# Pattern rule to compile a .c file from the src/ directory into a .o file
%.o: src/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

# Rule to clean up all generated files
clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean