#include <string.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include "../include/sstring.h"

bool string_valid(const char *str, const size_t length)
{
    // does string exist
    if(str == NULL){
        return false;
    }
    // does string have any length
    if(length == 0){
        return false;
    }
    // does string end in null terminating character
    for(size_t i = 0; i < length; i++){
        if(str[i] == '\0'){
            return true;
        }
    }
    return false;
}

char *string_duplicate(const char *str, const size_t length)
{
    // does string exist
    if(str == NULL){
        return NULL;
    }
    // more validation
    if(length == 0){
        return NULL;
    }
    // bounded scan for null terminator
    size_t copy_length = 0;
    while(copy_length < length && str[copy_length] != '\0'){
        ++copy_length;
    }
    char *dst = (char *)malloc(copy_length + 1);
    if(dst == NULL){
        return NULL;
    }
    if(copy_length > 0) {
        memcpy(dst, str, copy_length);
    }
    dst[copy_length] = '\0';
    return dst;
}

bool string_equal(const char *str_a, const char *str_b, const size_t length)
{
    // check if strings exists
    if(str_a == NULL || str_b == NULL){
        return false;
    }
    // if the length; ++i {
    // is 0 its an empty string
    if(length == 0){
        return false;
    }
    // start looping thru the string
    for(size_t i = 0; i < length; ++i){
        unsigned char a = (unsigned char) str_a[i];
        unsigned char b = (unsigned char) str_b[i];
        if(a != b){ // compare them
            return false;
        }
        if(a == '\0'){
            return true;
        }
    }
    return true;
}

int string_length(const char *str, const size_t length)
{
    // does string exist
    if(str == NULL){
        return -1;
    }
    // does string have length
    if(length == 0){
        return -1;
    }
    // start looping thru string
    for(size_t i = 0; i < length; ++i){
        if(str[i] == '\0'){
            return (int)i; //number of characters before terminator
        }
    } 
    return -1; // none found
}

int string_tokenize(const char *str, const char *delims, const size_t str_length, char **tokens, const size_t max_token_length, const size_t requested_tokens)
{
    // parameter validation
    if(str == NULL || delims == NULL || tokens == NULL){
        return 0;
    }
    if(str_length == 0 || requested_tokens == 0|| max_token_length == 0){
        return 0;
    }
    size_t i = 0;
    int count = 0;
    while(i < str_length && (size_t)count < requested_tokens){
        // skip leading delimters
        while(i < str_length){
            char c = str[i];
            if(c == '\0'){
                return count;   // edn of string
            }
            if(strchr(delims, (unsigned char)c) != NULL){ // delimiter
                ++i;
                continue;
            }
            break; // non-delimiter start
        }
        if(i >= str_length || str[i] == '\0'){
            break; // nothing left
        }
        // mark token start, then go to next delimiter
        size_t start = i;
        while(i < str_length){
            char c = str[i];
            if(c == '\0'){
                break;
            }
            if(strchr(delims, (unsigned char)c) != NULL){
                break;
            }
            ++i;
        }
        size_t token_length = i - start; // length without null term
        // check that dest slot exists and fits
        if(tokens[count] == NULL){
            return -1;
        }
        if(token_length + 1 > max_token_length){
            return -1;
        }
        // copy and terminate
        if(token_length > 0){
            memcpy(tokens[count], str + start, token_length);
        }
        tokens[count][token_length] = '\0';
        ++count;
    }
    return count;
}

bool string_to_int(const char *str, int *converted_value)
{
    if(str == NULL || converted_value == NULL){
        return false;
    }
    errno = 0;
    char *end = NULL;
    //strtol handles leading whitespace
    long val = strtol(str, &end, 10); // base 10 for decimal
    // no digits consumed is invalid
    if(end == str){ 
        return false;
    }
    // detect overflow or underflow
    if(errno == ERANGE){
        return false;
    }
    // round trip cast to check int range
    int temp = (int)val;
    if((long)temp != val){
        return false; // doesnt fit in int
    }
    //success
    *converted_value = (int)val;
    return true;
}
