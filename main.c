#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

//strtok_r
#define MAX_CMD_LEN 256

static void write_str(int fd, const char *str){
    if(str != NULL){
        size_t len = strnlen(str,1024);
        write(fd,str,len);
    }

}


int main (void){
    char buf[MAX_CMD_LEN];

    write_str(STDOUT_FILENO,"Bem vindo ao Shell ENSEA \n"
                            "Para sair, escreva exit. \n");


    while(1){
        write_str(STDOUT_FILENO, "enseash % ");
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
            int status =0;
            waitpid(pid, &status, 0);
        }
    }

    return EXIT_SUCCESS;
}