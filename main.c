#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>


#define MAX_CMD_LEN 256
#define EXIT_CMD "exit"
#define EXIT_CMD_LEN 5




void write_string(int fd, const char *str){
    if(str != NULL){
        size_t len = strnlen(str,1024);
        write(fd,str,len);
    }

}

int main(void){
    char buf[MAX_CMD_LEN] = {0};

    write_string(STDOUT_FILENO, "Welcome to Shell ENSEA\n"
                            "To exit, write exit\n");


    while (1)
    {
        write_string(STDOUT_FILENO, "enseash % ");
            ssize_t n = read(STDIN_FILENO, buf, MAX_CMD_LEN -1);
        
        if(n<0){
            continue;
        }

        if( n == 0){
            /* Ctrl + D (EOF)*/
            write_string(STDOUT_FILENO, "Tchau Tchau...\n");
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



        if(strncmp(buf,EXIT_CMD,EXIT_CMD_LEN) == 0){
            write_string(STDOUT_FILENO, "Tchau Tchau...\n");
            break;
        }
    }
        



    return 0;
}