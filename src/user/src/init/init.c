#include "init.h"

int main(){
    int status;

    // TODO: change this to a proper home directory later
    chdir("/");

    pid_t pid = fork();

    // child = shell process
    if(!pid){
        char* args[] = { NULL };
        int fd = execvp("/bin/jsh", args);
        if(fd < 0){
            printf("Could not open file: %d\n", fd);
        }else{
            printf("Opened file at %d\n", fd);     
        }
        exit(0);
    }

    while(1){
        waitpid(-1, &status, 0);
        if(status){
            printf("Ya fucked something up dingus (status = %d)\n", status);
        }
    }
    return -1;
}