#include "jsh.h"
#include <string.h>

static char path[256] = "/bin/";
static char cmd[1025];
static char* argbuf[64];

void parse_command(char* inc_cmd){
    pid_t pid = fork();
    if(pid){
        int status;
        waitpid(pid, &status, 0);
    }else{
        // copy the full command into a mutable array
        u64 command_len = strlen(inc_cmd);
        memcpy(cmd, inc_cmd, command_len);

        // separate the string based on spaces, which will become the argv
        const char* sep = " ";
        char* token = strtok(cmd, sep);

        if(token){
            argbuf[0] = token;
            int n_tokens = 1;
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
        printf("Attempting to open binary '%s'\n", path);

        execvp(path, argbuf);
        _exit(127);
    }
}