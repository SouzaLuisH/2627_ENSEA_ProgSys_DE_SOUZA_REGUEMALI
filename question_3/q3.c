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
    int has_status =0;
    int last_status =0;

    
    char *argv[MAX_TOKEN_LEN];

    int argc =0;
    char *save_pointer;

    write_str(STDOUT_FILENO,"Bienvenue dans le shell ENSEA \n"
                            "Pour sortir, ecrivez exit. \n");


    while(1){
        print_status(has_status, last_status, get_elapsed_time_ms(start_time_cmd,end_time_cmd));

        ssize_t n = read(STDIN_FILENO, buf, MAX_CMD_LEN -1);
 
        if(n<0){
            continue;
        }

        if( n == 0){
            /* Ctrl + D (EOF)*/
            write_str(STDOUT_FILENO, "Tchau Tchau...\n");
            break;
        }
        
        buf[n] = '\0'; // turn it into a valid string so strchr can be used
        char *newline = strchr(buf, '\n'); //look for the '\n' from Enter to replace it
        if(newline != NULL){
            *newline = '\0';
        }
        if(buf[0] == '\0'){
            continue;
        }


        //------------------------ MOVE TO A FUNCTION -------------------------
        argc=0;
        char *token = strtok_r(buf," \t\n",&save_pointer);
        while( token != NULL && argc<MAX_TOKEN_LEN-1){
            argv[argc++] = token;
            token = strtok_r(NULL," \t\n",&save_pointer);
        }
        argv[argc] = NULL;

        //---------------------------------------------------------------------



        if(strncmp(buf,"exit",5) == 0){
            write_str(STDOUT_FILENO, "Tchau Tchau...\n");
            break;
        }



        pid_t pid = fork();

        if(pid < 0){
            write_str(STDERR_FILENO, "fork failed\n");
            continue;
        }

        if(pid == 0) {
            /* Redirections are done in the child only,
               so the shell keeps its own stdin/stdout */
            execvp(argv[0],argv);
            /* execvp only returns on failure */
            write_str(STDERR_FILENO, "exec failed\n");
            _exit(EXIT_FAILURE);
        }else{
            waitpid(pid, &last_status, 0);
        }
    }

    return EXIT_SUCCESS;
}
