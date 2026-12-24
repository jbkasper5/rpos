#include "cat.h"

static void read_file(FILE* f){
    // allocate 4KiB
    int bufsize = 4096;

    char* buf = (char*) malloc(sizeof(char) * bufsize + 1);

    fseek(f, 0, SEEK_SET);

    size_t bytes_read;

    // read and print the buffer
    while((bytes_read = fread(buf, sizeof(char), bufsize, f))){
        if(bytes_read){
            buf[bytes_read] = '\0';
        }
        printf("%s\n", buf);
    }
    if(ferror(f)){
        perror("cat");
    }
}

int main(int argc, char** argv){
    if(argc != 2){
        printf("cat: %d parameters received, expected 2.\n", argc);
        return -1;
    }

    FILE* f = fopen(argv[1], "rb");

    if(!f){
        printf("cat: '%s' not found.\n", argv[0]);
        return -1;
    }

    read_file(f);

    return 0;
}