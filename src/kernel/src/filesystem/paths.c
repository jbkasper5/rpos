#include "filesystem/paths.h"


static void consume(char** destp, char** srcp, int chars){
    char* dest = *destp;
    char* src = *srcp;

    // copy the specified characters from src to dest, moving the original pointers (including the '/' sep)
    for(int i = 0; i < chars; i++){
        *dest = *src;
        dest++;
        src++;
    }

    // if src is null, we can't copy it and advance. Otherwise, we want to copy the '/' and advance
    if(*src){
        *dest = *src;
        dest++;
        src++;
    }

    // skip over the next '/'
    *destp = dest;
    *srcp = src;
}

static void parse_component(char** destp, char** srcp, const char* origin){
    // we assume the starting character is 1 after the most recent '/' separator

    char* dest = *destp;
    char* src = *srcp;
    char c;
    int component_len = 0;
    bool eos;

    // evaluate the number of characters belonging to the current component
    while((c = *src) && c != '/'){
        component_len++;
        src++;
    }

    eos = ((*src) == 0);
    src -= component_len;

    if(*src == '.'){
        if(component_len == 1){
            // single dot, so ignore entirely
            src += component_len;
            if(!eos) src++;

            *destp = dest;
            *srcp = src;
            return;
        }else if(component_len == 2 && *(src + 1) == '.'){
            // double dot, so walk back (unless we're at the end)
            src += component_len;
            if(!eos) src++;

            // the current `dest` contains garbage, we only know the state of the previous `dest`, so we decrement first
            dest--;

            // since the directly previous `dest` should be a '/', we need to back up one more time, but first
            // we need to verify it's not the origin
            if(dest != origin){
                dest--;
                while(*dest != '/') dest--;
            }

            // since the rule is that parsing is supposed to leave us after the '/', we have to add 1 back
            *destp = dest + 1;
            *srcp = src;
            return;
        }
    }else if(*src == '/'){
        // this case means we encountered a double slash (or more), so we should advance to the next non-slash
        while(*src == '/') src++;
        *destp = dest;
        *srcp = src;
        return;
    }

    // for any other case, we just consume the component from the length we derived
    consume(destp, srcp, component_len);
}

// IN-PLACE
i64 path_clean(char* str){
    if(*str != '/'){
        return -EINVAL;
    }

    // advance past the leading '/'
    char* dest = str + 1;
    char* curr = str + 1;
    char c;

    // should now start parsing components, starting from the character following the root '/'
    while((c = *curr)){
        parse_component(&dest, &curr, str);
    }
    // null terminate the destination
    *dest = '\0';

    // trim off any training '/'s that have been parsed
    if((dest - 1) != str && dest[-1] == '/'){
        dest--;
        *dest = '\0';
    }

    return dest - str;
}

// COPY
i64 path_join(char* dest, size_t dest_size, const char* base_str, const char* new_str){
    if(base_str[0] != '/'){
        WARNING("Provided base string is not absolute. \n");
        return -EINVAL;
    }

    int base_len = strlen(base_str);
    int append_len = strlen(new_str);

    // if the second string is absolute, ignore the first string
    if(new_str[0] == '/'){
        if(append_len + 1 > dest_size) return -ENAMETOOLONG;

        // copy the string into the joined path
        memcpy(dest, new_str, append_len);

        // add the null terminator
        dest[append_len] = '\0';

        // return the new string length
        return append_len;
    }


    // + 2 indicative of the NULL terminator and the extra '/' separator
    if(base_len + append_len + 2 > dest_size) return -ENAMETOOLONG;

    // copy the base over
    memcpy(dest, base_str, base_len);

    // enforce the base_string ends with a path separator
    dest[base_len] = '/';

    // copy second string
    memcpy(dest + base_len + 1, new_str, append_len);

    // add the null terminator to the new path
    dest[base_len + append_len + 1] = '\0';

    // return the new string length
    return base_len + append_len + 1;
}

u64 resolve_path(const char* path, u64 start_inode, path_properties* p){
    u32 len = strlen(path);
    char* str = (char*) kmalloc(len + 1);
    if(!str){
        return -ENOMEM;
    }
    ext4_inode* nodeptr = (ext4_inode*) kmalloc(sizeof(ext4_inode));
    if(!nodeptr){
        kfree(str);
        return -ENOMEM;
    }

    memcpy(str, path, len);
    str[len] = '\0';

    char* savestr;
    char* token = strtok(str, '/', &savestr);

    i64 err = read_inode(nodeptr, start_inode);

    if(IS_ERR(err)){
        kfree(str);
        kfree(nodeptr);
        return err;
    }

    u64 inode = start_inode;

    while(token){
        inode = lookup(nodeptr, token);
        if(IS_ERR(inode)){
            WARNING("FILE NOT FOUND. Could not resolve '%s' in '%s'.\n", token, path);
            kfree(str);
            kfree(nodeptr);
            return -ENOENT;
        }
        err = read_inode(nodeptr, inode);
        if(IS_ERR(err)){
            kfree(str);
            kfree(nodeptr);
            return -ENOENT;
        }
        token = strtok(NULL, '/', &savestr);
    }

    p->inode = inode;
    p->mode = nodeptr->i_mode;
    p->size = file_size(nodeptr);

    kfree(str);
    kfree(nodeptr);

    return inode;
}