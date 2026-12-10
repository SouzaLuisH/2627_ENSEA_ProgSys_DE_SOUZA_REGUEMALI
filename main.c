#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

//strtok_r
#define MAX_CMD_LEN 256

static void write_str(int fd, const char *str){
    if(str != NULL){
        size_t len = strnlen(str,1024);
        write(fd,str,len);
    }

}


void print_status(int has_status, int status, long time){
    char prompt[64];
    if(has_status){
        snprintf(prompt,64,"enseash %ld %%",time);
    }
    else{
        write_str(STDOUT_FILENO, "enseash % ");
    }
}

int main (void){
    char buf[MAX_CMD_LEN];
    struct timespec start, end;
    int has_status =0;
    int last_status =0;
    long elapsed =0;


    write_str(STDOUT_FILENO,"Bem vindo ao Shell ENSEA \n"
                            "Para sair, escreva exit. \n");


    while(1){
        print_status(has_status, last_status, elapsed);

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

        if(strncmp(buf,"exit",5) == 0){
            write_str(STDOUT_FILENO, "Tchau Tchau...\n");
            break;
        }


        pid_t pid = fork();
        clock_gettime(CLOCK_MONOTONIC,&start);

        if(pid < 0){
            write_str(STDERR_FILENO, "fork failed\n");
            continue;
        }

        if(pid == 0) {
            char *const argv[] = {buf, NULL};
            execvp(buf,argv);
            write_str(STDERR_FILENO, "exec failed\n");
            _exit(EXIT_FAILURE);
        }else{
            waitpid(pid, &last_status, 0);
            clock_gettime(CLOCK_MONOTONIC,&end);
            has_status = 1;
            elapsed = (end.tv_sec - end.tv_sec) + (end.tv_nsec - end.tv_nsec)/1e9;
        }
    }

    return EXIT_SUCCESS;
}