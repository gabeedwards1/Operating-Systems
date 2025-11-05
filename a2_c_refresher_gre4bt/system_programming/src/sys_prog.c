#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>

#include "../include/sys_prog.h"

// LOOK INTO OPEN, READ, WRITE, CLOSE, FSTAT/STAT, LSEEK
// GOOGLE FOR ENDIANESS HELP

bool bulk_read(const char *input_filename, void *dst, const size_t offset, const size_t dst_size)
{
    // validate
    if(input_filename == NULL || dst == NULL){
        return false;
    }
    if(dst_size == 0){
        return false; // nothing to read
    }
    // reject empty or newline only filenames
    if(input_filename[0] == '\0'){
        return false;
    }
    if(strchr(input_filename, '\n') != NULL){
        return false;
    }
    // open file
    int fd = open(input_filename, O_RDONLY);
    if(fd < 0){
        return false;
    }
    // get file size to validate offset and range
    struct stat st;
    if(fstat(fd, &st) != 0){close(fd); return false;}
    off_t file_size = st.st_size;
    // offset must be within file
    // range cant go past eof
    if((off_t)offset > file_size){
        close(fd); 
        return false;
    }
    off_t span = file_size - (off_t)offset;
    if(dst_size > (size_t)span){
        close(fd); 
        return false;
    }
    // seek to starting offset
    if (lseek(fd, (off_t)offset, SEEK_SET) == (off_t)-1) {
        close(fd); 
        return false;
    }
    // read exactly dst_bytes
    uint8_t *out = (uint8_t *)dst;
    size_t remaining = dst_size;
    while (remaining > 0) {
        ssize_t n = read(fd, out, remaining);
        if (n < 0) {
            if (errno == EINTR) continue; // retry if interrupted
            close(fd); 
            return false;
        }
        if (n == 0) { // eof before reading all bytes
            close(fd); 
            return false;
        }
        out += (size_t)n;
        remaining -= (size_t)n;
    }
    if (close(fd) != 0) return false;
    return true;
}

bool bulk_write(const void *src, const char *output_filename, const size_t offset, const size_t src_size)
{
    // parameter checks
    if(src == NULL || output_filename == NULL){
        return false;
    }
    if(src_size == 0){
        return false; // nothing to write
    }
    // reject empty null and newline only paths per tests
    if(output_filename[0] == '\0'){
        return false;
    }
    if(strchr(output_filename, '\n') != NULL){
        return false;
    }
    // open for write create if missing
    int fd = open(output_filename, O_WRONLY | O_CREAT, S_IRUSR 
        | S_IWUSR | S_IRGRP | S_IROTH); // owner read, owner write, group read, others read
    if(fd < 0){
        return false;
    }
    // position to the requested offset
    if(lseek(fd, (off_t)offset, SEEK_SET) == (off_t)-1){
        close(fd);
        return false;
    }
    // write exactly src_size bytes
    const uint8_t *p = (const uint8_t *)src;
    size_t remaining = src_size;
    while(remaining > 0) {
        ssize_t n = write(fd, p, remaining);
        if(n < 0){
            if(errno == EINTR) continue; // interrupted
            close(fd);
            return false;
        }
        if(n == 0){ // should not happen on write
            close(fd);
            return false;
        }
        p += (size_t)n;
        remaining -= (size_t)n;
    }
    if(close(fd) != 0){
        return false;
    }
    return true;
}


bool file_stat(const char *query_filename, struct stat *metadata)
{
    // param checks
    if(query_filename == NULL || metadata == NULL){
        return false;
    }
    if(query_filename[0] == '\0'){
        return false; // empty path is invalid
    }
    // path based stat which fills out metadata on success
    if(stat(query_filename, metadata) != 0){
        return false; // file missing or error
    }
    return true;
}

bool endianess_converter(uint32_t *src_data, uint32_t *dst_data, const size_t src_count)
{
    // param check
    if (src_data == NULL || dst_data == NULL) return false;
    if (src_count == 0) return false;
    // treat 32 bit arrays as raw byte arrays
    const uint8_t *s = (const uint8_t *)src_data;
    uint8_t *d = (uint8_t *)dst_data;
    // process each 32 bit word by reversing its 4 bytes
    for (size_t i = 0; i < src_count; ++i) {
        const uint8_t *in  = s + 4*i; // bytes of input word
        uint8_t *out = d + 4*i;       // bytes of output word
        out[0] = in[3]; // most significant byte goes first
        out[1] = in[2];
        out[2] = in[1];
        out[3] = in[0]; // least significant byte goes last
    }
    return true;
}

