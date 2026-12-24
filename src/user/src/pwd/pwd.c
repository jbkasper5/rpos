#include "pwd.h"

#define BUFSIZE         1024

char buf[BUFSIZE + 1];

int main(){
    memset(buf, 0, BUFSIZE + 1);
    char* res = getcwd(buf, BUFSIZE);
    
    if(!res){
        printf("%s\n", strerror(errno));
        return -1;
    }else{
        printf("%s\n", buf);
    }
    return 0;
}