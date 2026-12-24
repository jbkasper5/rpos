#include "builtins_table.h"

// returns the index of the matching builtin, otherwise -1
int check_builtin(char* cmd){
    int arr_size = sizeof(builtins) / sizeof(builtins[0]);
    for(int i = 0; i < arr_size; i++){
        if(strncmp(cmd, builtins[i], strlen(builtins[i])) == 0){
            return i;
        }
    }
    return -1;
}

int do_builtin(int builtin_no, int argc, char** argbuf){
    builtin_fn f = builtin_table[builtin_no];
    if(f){
        return f(argc, argbuf);
    }else{
        printf("ERROR: builtin `%d` not defined.\n", builtin_no);
    }
    return -1;
}

int bi_cd(int argc, char** argv){
    printf("Doin CD...\n");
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

    printf("Ret is: %d\n", ret);

    if(ret){
        printf("ERR: Unexpected return from `chdir`: %d\n", ret);
    }

    return 0;
}

int bi_exit(int argc, char** argv){
    printf("argc: %d\n", argc);
    printf("argv: %p\n", argv);
    return 0;
}