#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "../include/arrays.h"

// LOOK INTO MEMCPY, MEMCMP, FREAD, and FWRITE

bool array_copy(const void *src, void *dst, const size_t elem_size, const size_t elem_count)
{
    // check to see if they exist
    if(!src || !dst){
        return false;
    }
    // make sure they aren't 0
    if (elem_count == 0 || elem_size == 0){
        return false;
    }
    // same buffer
    if(src == dst){
        return true;
    }
    // check for overflow in total byte count
    size_t total_size = elem_count * elem_size;
    if(elem_count != 0 && total_size / elem_count !=  elem_size){
        return false; // overflow happened
    }
    // use a good copy if range overlap, otherwise use memcpy
    const unsigned char *s = (const unsigned char *)src;
    unsigned char *d = (unsigned char*)dst;
    if((d < s + total_size) && (s < d + total_size)){
        // if regions overlap use memmove
        memmove(d, s, total_size);
    } else {
        // non overlap use memcpy
        memcpy(d, s, total_size);
    }
    return true;
}

bool array_is_equal(const void *data_one, void *data_two, const size_t elem_size, const size_t elem_count)
{
    // if there is no data return false
    if(data_one == NULL || data_two == NULL){
        return false;
    }
    // literally same memory address
    if(data_one == data_two){
        return true;
    }
    // if the arrays are empty return true
    if(elem_count == 0 || elem_size == 0){
        return false; // two empty arrays are equal
    }
    // we don't know the array type so lets compute the size
    size_t total_size = elem_count * elem_size;
    if(elem_count != 0 && total_size / elem_count !=  elem_size){
        return false; // overflow happened
    }
    // now compare bytes
    return memcmp(data_one, data_two, total_size) == 0;
}

ssize_t array_locate(const void *data, const void *target, const size_t elem_size, const size_t elem_count)
{
    // validation checks
    if(data == NULL || target == NULL){
        return -1;
    }
    // sanity checks
    if(elem_count == 0 || elem_size == 0){
        return -1;
    }
    // we don't know the array type so lets compute the size
    size_t total_size = elem_count * elem_size;
    if(elem_count != 0 && total_size / elem_count !=  elem_size){
        return -1; // overflow happened
    }
    // start searching
    const unsigned char *base = (const unsigned char *)data;
    // loop thru array and compute address of current element
    for(size_t i = 0; i < elem_count; i++){
        const void *current = base + (i * elem_size);
        if(memcmp(current, target, elem_size) == 0){
            return (size_t)i; // ith element found
        }
    }
    return -1; // not found
}

bool array_serialize(const void *src_data, const char *dst_file, const size_t elem_size, const size_t elem_count)
{
    // no file nothing to write to
    if(dst_file == NULL){
        return false;
    }
    // no newline or carriage return
    if(strchr(dst_file, '\n') || strchr(dst_file, '\r')){
        return false;
    }
    // nothing to write
    if(elem_size == 0 || elem_count == 0){
        return false;
    }
    // still failure, nothing to write
    if(src_data == NULL){
        return false;
    }
    // check size
    size_t total_size = elem_count * elem_size;
    if(elem_count != 0 && total_size / elem_count !=  elem_size){
        return false; // overflow happened
    }
    // open the file
    FILE *fp = fopen(dst_file, "wb");
    if(fp == NULL){
        return false;
    }
    // start writing
    size_t write = fwrite(src_data, elem_size, elem_count, fp);
    if(write != elem_count){
        //try to close
        fclose(fp);
        return false;
    }
    // close
    if(fclose(fp) == EOF){
        return false;
    }
    return true;
}

bool array_deserialize(const char *src_file, void *dst_data, const size_t elem_size, const size_t elem_count)
{
    // no file nothing to read to
    if(src_file == NULL){
        return false;
    }
    // no newline or carraige return
    if(strchr(src_file, '\n') || strchr(src_file, '\r')){
        return false;
    }
    // nothing to read because size zero
    if(elem_size == 0 || elem_count == 0){
        return false;
    }
    // still failure, nothing to read
    if(dst_data == NULL){
        return false;
    }
    // check size
    size_t total_size = elem_count * elem_size;
    if(elem_count != 0 && total_size / elem_count !=  elem_size){
        return false; // overflow happened
    }
    // open the file
    FILE *fp = fopen(src_file, "rb");
    if(fp == NULL){
        return false;
    }
    // start reading
    size_t read = fread(dst_data, elem_size, elem_count, fp);
    if(read != elem_count){
        //try to close
        fclose(fp);
        return false;
    }
    // close
    if(fclose(fp) == EOF){
        return false;
    }
    return true;
}

