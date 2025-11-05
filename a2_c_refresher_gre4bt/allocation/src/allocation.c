#include "../include/allocation.h"
#include <stdlib.h>
#include <stdio.h>


void* allocate_array(size_t member_size, size_t nmember,bool clear)
{
    // usual checks and balances
    if(member_size == 0 || nmember == 0) return NULL;
    // overflow check
    size_t total = member_size * nmember;
    if(member_size != 0 && total / member_size != nmember){
        return NULL; // overflow
    }
    // allocate
    if(clear){
        // calloc also guards overflow 
        return calloc(nmember, member_size);
    } else {
        return malloc(total);
    }
    
}

void* reallocate_array(void* ptr, size_t size)
{
    // usual checks and balances
    if(ptr == NULL) return NULL;
    if(size == 0) {
        free(ptr);
        return NULL;
    }
    return realloc(ptr, size);
}

void deallocate_array(void** ptr)
{
    // free only if we have a pointer to pointer
    if(ptr == NULL){
        return;
    } 
    if(*ptr != NULL){
        free(*ptr);
        *ptr = NULL; // no dangling pointers
    }
}

char* read_line_to_buffer(char* filename)
{
    // checks and balances
    if(filename == NULL) return NULL;
    FILE* f = fopen(filename, "r");
    if(!f) return NULL;
    // scalable buffer
    size_t cap = 128;
    char* buf = (char*)malloc(cap);
    if(!buf){
        fclose(f);
        return NULL;
    }
    // init counters
    size_t len = 0;
    int ch;
    // fgetc return either an unsigned char or eof
    while((ch = fgetc(f)) != EOF){
        // ensure room for char + null terminator
        if(len + 1 >= cap){
            size_t newcap = cap * 2; // if full double the buffer
            char* temp = (char*)realloc(buf, newcap);
            if(!temp){
                free(buf);
                fclose(f);
                return NULL;
            }
            buf = temp;
            cap = newcap;
        }
        buf[len] = (char)ch;
        len++;
        if(ch == '\n'){
            break; // stop at end of line
        }
    }
    // if nothing read at all (empty file) return null
    if(len == 0 && ch == EOF){
        free(buf);
        fclose(f);
        return NULL;
    }
    // ensure space is exactly full
    if(len >= cap){
        char *temp = (char*)realloc(buf, cap + 1);
        if(!temp){
            free(buf);
            fclose(f);
            return NULL;
        }
        buf = temp;
        cap += 1;
    }
    buf[len] = '\0';
    fclose(f);
    return buf;
}
