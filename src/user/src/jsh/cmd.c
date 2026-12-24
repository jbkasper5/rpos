#include "jsh.h"
#include "builtins.h"
#include <string.h>

#define COMMAND_BUF_SIZE        1025
#define ARGBUF_BUF_SIZE         64

static char path[256] = "/bin/";
static char cmd[COMMAND_BUF_SIZE];
static char* argbuf[ARGBUF_BUF_SIZE];

void parse_command(char* inc_cmd){

    // copy the full command into a mutable array
    u64 command_len = strlen(inc_cmd);
    memcpy(cmd, inc_cmd, command_len);

    // separate the string based on spaces, which will become the argv
    const char* sep = " ";
    char* token = strtok(cmd, sep);

    int n_tokens = 1;
    if(token){
        argbuf[0] = token;
        n_tokens = 1;
        while((token = strtok(NULL, sep))){
            if(n_tokens < 63) argbuf[n_tokens++] = token;
        }
        argbuf[n_tokens] = '\0';
    }

    // first argument becomes the path of the binary to open
    char* copy = cmd;
    char* destcopy = path + 5;
    while(*copy){
        *destcopy++ = *copy++;
    }

    int builtin_no = check_builtin(argbuf[0]);
    if(builtin_no >= 0){
        printf("Doing builtin %d...\n", builtin_no);
        do_builtin(builtin_no, n_tokens, argbuf);
    }else{
        // printf("Attempting to open binary '%s'\n", path);
        pid_t pid = fork();
        if(pid){
            int status;
            waitpid(pid, &status, 0);
        }else{
            execvp(path, argbuf);
            _exit(127);
        }
    }
    memset(cmd, 0, COMMAND_BUF_SIZE);
    memset(argbuf, 0, ARGBUF_BUF_SIZE * sizeof(char*));
    memset((path + 5), 0, 250);
}