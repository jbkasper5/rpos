#include "ls.h"


int main(int argc, char** argv){
    printf("Argc: %d\n", argc);

    for(int i = 0; i < argc; i++){
        printf("arg%d: %s\n", i, argv[i]);
    }

    if(argc < 2){
        printf("Incorrect usage: ls <dir>\n");
        return 1;
    }

    DIR* dir = opendir(argv[1]);
    printf("dir: 0x%lx\n", (u64) dir);

    struct dirent* entry;

    errno = 0; // Reset errno before calling readdir to distinguish EOF from error
    while ((entry = readdir(dir)) != NULL) {
        printf("%s\n", entry->d_name);
    }

    return 0;
}