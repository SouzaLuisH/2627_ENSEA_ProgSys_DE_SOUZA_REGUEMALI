#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>



void write_str(int fd, const char *str){
    if(str != NULL){
        size_t len = strnlen(str,1024);
        write(fd,str,len);
    }

}

int main(void){
    write_str(STDOUT_FILENO, "Welcome to Shell ENSEA\n"
                            "To exit, write exit ");

    return 0;
}