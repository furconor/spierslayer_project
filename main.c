#include "state.h"
#include "parser.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main() {
    init_world();
    char line[2048]; // Max line length is 1024, but buffer extra just in case.

    while (1) {
        printf("» ");
        fflush(stdout);

        if (!fgets(line, sizeof(line), stdin)) {
            break;
        }

        // Remove trailing newline
        size_t len = strlen(line);
        if (len > 0 && line[len-1] == '\n') {
            line[len-1] = '\0';
        }

        // Handle Exit
        // Trim line first
        char *ptr = line;
        while (*ptr == ' ') ptr++;
        char *end = ptr + strlen(ptr) - 1;
        while (end >= ptr && *end == ' ') {
            *end = '\0';
            end--;
        }

        if (strcmp(ptr, "Exit") == 0) {
            break;
        }

        if (strlen(ptr) == 0) {
            // "lines consisting entirely of whitespace... will not appear in the input"
            // But let's handle just in case.
            continue;
        }

        process_line(ptr);
    }

    return 0;
}
