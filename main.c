#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

//strtok_r
#define MAX_CMD_LEN 256
#define MAX_TOKEN_LEN 64

static void write_str(int fd, const char *str){
    if(str != NULL){
        size_t len = strnlen(str,1024);
        write(fd,str,len);
    }

}

void print_status(int has_status, int status, long time){
    char prompt[MAX_CMD_LEN];

    if(has_status){
        snprintf(prompt,sizeof(prompt),"enseash [%ldms] %% ",time);
        write_str(STDOUT_FILENO, prompt);
    }
    else{
        write_str(STDOUT_FILENO, "enseash % ");
    }
}

long get_elapsed_time_ms(struct timespec start, struct timespec end){
    return (end.tv_sec - start.tv_sec)*1000 + (end.tv_nsec - start.tv_nsec)/1000000;
}

int main (void){
    char buf[MAX_CMD_LEN];
    struct timespec start_time_cmd, end_time_cmd;
    int has_status =0;
    int last_status =0;


    char *argv[MAX_TOKEN_LEN];
    int argc =0;
    char *save_pointer;

    write_str(STDOUT_FILENO,"Bem vindo ao Shell ENSEA \n"
                            "Para sair, escreva exit. \n");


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
        
        buf[n] = '\0'; // transformo em string valida para usar strchr
        char *newline = strchr(buf, '\n'); //procuro \n do enter para trocar
        if(newline != NULL){
            *newline = '\0';
        }
        if(buf[0] == '\0'){
            continue;
        }


        //espaco para criar os tokens

        char *token = strtok_r(buf," \t\n",&save_pointer);
        while( token != NULL && argc<MAX_TOKEN_LEN-1){
            argv[argc++] = token;
            token = strtok_r(NULL," \t\n",&save_pointer);
        }
        argv[argc] = NULL;


        if(strncmp(buf,"exit",5) == 0){
            write_str(STDOUT_FILENO, "Tchau Tchau...\n");
            break;
        }


        clock_gettime(CLOCK_MONOTONIC,&start_time_cmd);
        pid_t pid = fork();

        if(pid < 0){
            write_str(STDERR_FILENO, "fork failed\n");
            continue;
        }

        if(pid == 0) {
            execvp(argv[0],argv);
            write_str(STDERR_FILENO, "exec failed\n");
            _exit(EXIT_FAILURE);
        }else{
            waitpid(pid, &last_status, 0);
            clock_gettime(CLOCK_MONOTONIC,&end_time_cmd);
            has_status = 1;
        }
    }

    return EXIT_SUCCESS;
}