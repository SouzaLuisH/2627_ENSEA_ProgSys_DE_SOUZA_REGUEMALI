#include <sys/types.h>
#include <time.h>
#include <sys/wait.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include "aux.h"

#define MAX_CMD_LEN 256
#define MAX_TOKEN_LEN 64


int main (void){
    char buf[MAX_CMD_LEN];
    struct timespec start_time_cmd, end_time_cmd;
    /* no status to display before the first command */
    int has_status =0;
    int last_status =0;


    write_str(STDOUT_FILENO,"Bienvenue dans le shell ENSEA \n"
                            "Pour sortir, ecrivez exit. \n");


        print_status(has_status, last_status, get_elapsed_time_ms(start_time_cmd,end_time_cmd));

    return EXIT_SUCCESS;
}
