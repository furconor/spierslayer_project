#ifndef PARSER_H
#define PARSER_H

#include "state.h"

void process_line(char *line);
bool is_valid_name(const char *name);
bool is_positive_integer(const char *str);

#endif
