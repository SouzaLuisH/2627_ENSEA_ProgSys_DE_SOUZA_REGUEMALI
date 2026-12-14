#include "aux.h"
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#define MAX_CMD_LEN 256
#define MAX_TOKEN_LEN 64

void write_str(int fd, const char *str) {
    if (str != NULL) {
        size_t len = strnlen(str, 1024);
        write(fd, str, len);
    }
}

void print_status(int has_status, int status, long time) {
    char prompt[MAX_CMD_LEN];

    if (has_status) {
        snprintf(prompt, sizeof(prompt), "enseash [%ldms] %% ", time);
        write_str(STDOUT_FILENO, prompt);
    } else {
        write_str(STDOUT_FILENO, "enseash % ");
    }
}

long get_elapsed_time_ms(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) * 1000 + (end.tv_nsec - start.tv_nsec) / 1000000;
}
