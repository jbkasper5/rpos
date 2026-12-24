#include "cd.h"

int main(int argc, char** argv){
    // 'cd' is arg 1, 
    if(argc > 2){
        printf("ERR: Too many arguments received. Expected <= 1, got %d.\n", argc);
        return -1;
    }
    if(!argv){
        printf("ERR: unexpected argv!\n");
        return -1;
    }

    int ret;

    if(argc == 2){
        // if an argument is specified, change dir to that argument
        ret = chdir(argv[1]);
    }else{
        // if no argument is specified, it's asking to change to the root
        ret = chdir("/");
    }

    if(!ret){
        printf("ERR: Unexpected return from `chdir`: %d\n", ret);
    }

    return 0;
}