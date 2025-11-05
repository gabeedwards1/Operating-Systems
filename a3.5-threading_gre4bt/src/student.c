// Provided includes
#include <stdio.h>
#include "ImageFile.h"

// Student-written includes
#include <pthread.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>
#include <unistd.h> 

// Student-written Globals (if any)

static int Global_Max_Threads = MAX_THREADS; // cap concurrent threads 

// struct for thread tasks
typedef struct{
    PFileHandle pFH;                
    unsigned long startLocation;    // absolute offset in the file
    unsigned long size;             // bytes to write for this block
    int blockIndex;                 // just for progress printing
} WriteTask;

// pthread entry point
static void *ThreadWrite(void *arg);

// Student-written Functions
void InitTesting(void)
{
    // nothing needed for my implementation
}

int StudentWriteDelegate(   FILE * fp, uint8_t * pData, 
                            unsigned long startLocation, unsigned long size)
{
    // no sneaky empty files or data
    if (fp == NULL || pData == NULL) return 0;

    // get the fd behind FILE* and compute the slice we need to write
    int fd = fileno(fp);
    uint8_t *blockData = pData + startLocation;

    // write exactly 'size' bytes at absolute file offset 'startLocation'
    ssize_t written = pwrite(fd, blockData, size, (off_t)startLocation);
    if (written < 0) {
        // could perror here if needed
        return 0;
    }
    if ((unsigned long)written != size) {
        // partial write shouldnt happen, treat it as a failure
        return 0;
    }
    return 1; // major W, all good
}

// thrad function that performs a single block write
static void *ThreadWrite(void *arg)
{
    WriteTask *task = (WriteTask *)arg;

    // call the library to write this block
    int ok = WriteToImageFile(task->pFH,
        StudentWriteDelegate,
        task->startLocation,
        task->size);

    if (ok == 0) {
        // print something useful if a block failed
        fprintf(stderr, "\n[error] block %d failed (start=%lu size=%lu)\n",
                task->blockIndex, task->startLocation, task->size);
    } else {
        // on success print the block index 
        printf("%d ", task->blockIndex);
    }
    // task was heap-alloacted before pthread_create
    free(task);
    return NULL;
}

void WriteImage(PFileHandle pFH)
{
    // nothing to do if handle is bad
    if(pFH == NULL) return;

    // totaly bytes of the image
    unsigned long totalSize = GetDataSize(pFH);
    if(totalSize == 0) return;

    // fixed block size from JimR
    unsigned long blockSize = MAX_BLOCK_SIZE;
    
    // compute number of blocks
    unsigned long numBlocks = totalSize / blockSize;
    if((totalSize % blockSize) != 0){
        numBlocks++;
    }

    // dont spaw more threads that blocks we actually have
    int limit = Global_Max_Threads;
    if(numBlocks < (unsigned long)limit){
        limit = (int)numBlocks;
    }

    // one batch worth of pthread handles
    pthread_t *threads = (pthread_t *)malloc(sizeof(pthread_t) * limit);
    if(threads == NULL){
        fprintf(stderr, "[error] failed to allocate thread array\n");
        return;
    }

    // looks pretty
    printf("Writing blocks ");

    // walk blocks and batch launch up to limit
    unsigned long nextBlock = 0;

    while(nextBlock < numBlocks){
        int launched = 0;

        // launch up to global max threads in this batch
        while(launched < limit && nextBlock < numBlocks){
            unsigned long start = nextBlock * blockSize;

            // figure out size for this block
            unsigned long remaining = totalSize - start;
            unsigned long size;
            if(remaining < blockSize){
                size = remaining;
            } else {
                size = blockSize;
            }

            // build per thread payload
            WriteTask *task = (WriteTask *)malloc(sizeof(WriteTask));
            if(task == NULL){
                fprintf(stderr, "\n[error] failed to allocate WriteTask\n");
                break;
            }

            task->pFH = pFH;
            task->startLocation = start;
            task->size = size;
            task->blockIndex = (int)nextBlock;
            
            // start the thread
            int returnCode = pthread_create(&threads[launched], NULL, ThreadWrite, task);
            if(returnCode != 0){
                fprintf(stderr, "\n[error] pthread_create failed for block %lu (rc=%d)\n", nextBlock, returnCode);
                free(task);
                break;
            }

            // advance the counters
            launched++;
            nextBlock++;
        }

        // join the batch
        int i = 0;
        while(i < launched){
            pthread_join(threads[i], NULL);
            i++;
        }
    }
    // good looking newline for the progress stream
    printf("\n");

    // cleanup crew
    free(threads);
}

