#ifndef AUXILIARY_H
#define AUXILIARY_H

#include <time.h>

void write_str(int fd, const char *str);
void print_status(int has_status, int status, long time);
long get_elapsed_time_ms(struct timespec start, struct timespec end);

#endif
