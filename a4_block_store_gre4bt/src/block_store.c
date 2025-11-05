#include <stdio.h>
#include <stdint.h>
#include "bitmap.h"
#include "block_store.h"
// include more if you need
#include <stdlib.h>     // malloc/calloc/free
#include <string.h>     // memcpy/memset
#include <stdbool.h>    // bool type
#include <fcntl.h>      // open flags (O_RDONLY, O_WRONLY, O_CREAT, ...)
#include <unistd.h>     // read/write/close
#include <sys/stat.h>   // file modes
#include <sys/types.h>  // ssize_t
#include <errno.h>      // errno + error codes


// constants compliant with the assignment constraints
#define BLOCK_STORE_NUM_BLOCKS 2048
#define BLOCK_SIZE_BYTES       64
#define BLOCK_STORE_NUM_BYTES  (BLOCK_STORE_NUM_BLOCKS * BLOCK_SIZE_BYTES)

// fbm: 1 bit per block -> 2048 bits = 256 bytes = 4 blocks
#define BITMAP_SIZE_BITS   BLOCK_STORE_NUM_BLOCKS              // one bit per block
#define BITMAP_SIZE_BYTES  (BITMAP_SIZE_BITS / 8)              // 2048 / 8 = 256 bytes
#define BITMAP_START_BLOCK 1022
#define BITMAP_NUM_BLOCKS  (BITMAP_SIZE_BYTES / BLOCK_SIZE_BYTES) // 256 / 64 = 4

// bounds helpers --- "is this one of the FBM blocks?"
#define IN_RANGE(id) ((id) < BLOCK_STORE_NUM_BLOCKS)
#define IS_FBM_BLOCK(id) ((id) >= BITMAP_START_BLOCK && (id) < (BITMAP_START_BLOCK + BITMAP_NUM_BLOCKS))


// i didn't need this
// You might find this handy.  I put it around unused parameters, but you should
// remove it before you submit. Just allows things to compile initially.
// #define UNUSED(x) (void)(x)

// ---------------- opaque object ----------------
typedef struct block_store {
    uint8_t  *data;     // full device bytes (128 KiB)
    bitmap_t *fbm;      // bitmap overlay that points into fbm bytes in `data`
} block_store_t;

// ---------------- internal helpers ----------------

// compute pointer to start of block 'block_id'
// (pointer math: base + id * block_size)
static inline uint8_t *bs_block_ptr(const block_store_t *bs, size_t block_id) {
    return bs->data + (block_id * BLOCK_SIZE_BYTES);
}

// mark the fbm's own storage blocks as "used", so allocator won't return them
static void bs_reserve_fbm_blocks(block_store_t *bs) {
    for (size_t b = BITMAP_START_BLOCK; b < BITMAP_START_BLOCK + BITMAP_NUM_BLOCKS; ++b) {
        bitmap_set(bs->fbm, b);  // set bit == in use
    }
}

// assignment functions

// create a new device in memory (zeroed)
// overlay the fbm onto the correct 4 blocks in the middle
block_store_t *block_store_create()
{
    block_store_t *bs = (block_store_t *)calloc(1, sizeof(block_store_t)); // zero fields
    if (!bs) return NULL;

    // allocate the raw device buffer (128 KiB), zero-filled
    bs->data = (uint8_t *)calloc(1, BLOCK_STORE_NUM_BYTES);
    if (!bs->data) { free(bs); return NULL; }

    // figure out where the fbm bytes live inside 'data'
    uint8_t *fbm_region = bs_block_ptr(bs, BITMAP_START_BLOCK);  // start of block 1022

    // create an overlay bitmap: bitmap will use fbm_region directly (no copy)
    bs->fbm = bitmap_overlay(BITMAP_SIZE_BITS, fbm_region);
    if (!bs->fbm) {
        free(bs->data);
        free(bs);
        return NULL;
    }

    // mark the 4 fbm blocks themselves as used (so we never hand them out)
    bs_reserve_fbm_blocks(bs);

    return bs;
}

// skate & destroy!!
// note: fbm is an overlay, so bitmap_destroy frees only control struct, not fbm_region bytes
void block_store_destroy(block_store_t *const bs)
{
    if (!bs) return;
    bitmap_destroy(bs->fbm); // frees overlay object, not the underlying memory
    free(bs->data);          // free the single big device buffer
    free(bs);                // free the container
}

// allocate the first free non-fbm block and return its id
// SIZE_MAX means "no space" or "bad input"
size_t block_store_allocate(block_store_t *const bs)
{
    if (!bs || !bs->fbm) return SIZE_MAX;

    // find first zero bit in the fbm
    size_t id = bitmap_ffz(bs->fbm);
    if (id == SIZE_MAX) return SIZE_MAX; // device full

    // extra safety: in case id somehow points into fbm storage or out of range
    if (!IN_RANGE(id) || IS_FBM_BLOCK(id)) {
        // linear scan to find the first free, non-fbm block
        for (size_t i = 0; i < BLOCK_STORE_NUM_BLOCKS; ++i) {
            // bit clear -> free and not one of the fbm blocks
            if (!bitmap_test(bs->fbm, i) && !IS_FBM_BLOCK(i)) {
                id = i;
                break;
            }
        }
        // if we still dont have a valid id, bail
        if (id >= BLOCK_STORE_NUM_BLOCKS || IS_FBM_BLOCK(id)) return SIZE_MAX;
    }

    bitmap_set(bs->fbm, id); // flip bit to "used"
    return id;
}

// request a specific block id
// returns false if id invalid, fbm block, or already used
bool block_store_request(block_store_t *const bs, const size_t block_id)
{
    if (!bs || !bs->fbm) return false;        // device not ready
    if (!IN_RANGE(block_id)) return false;    // out of range
    if (IS_FBM_BLOCK(block_id)) return false; // can't request fbm storage
    if (bitmap_test(bs->fbm, block_id)) return false; // already in use

    bitmap_set(bs->fbm, block_id); // mark as used
    return true;
}

// free a block (freeing a free block just does nothing)
void block_store_release(block_store_t *const bs, const size_t block_id)
{
    if (!bs || !bs->fbm) return;             // no device
    if (!IN_RANGE(block_id)) return;         // invalid id
    if (IS_FBM_BLOCK(block_id)) return;      // don't free fbm storage

    if (bitmap_test(bs->fbm, block_id)) {    // only reset if currently set
        bitmap_reset(bs->fbm, block_id);     // flip bit to "free"
    }
}

// count how many blocks are "in use" (includes the 4 fbm blocks)
// SIZE_MAX if bs/fbm is null
size_t block_store_get_used_blocks(const block_store_t *const bs)
{
    if (!bs || !bs->fbm) return SIZE_MAX;
    return bitmap_total_set(bs->fbm);        // fast count via lookup table
}

// count how many blocks are "free" (total - used)
// guard against weird corruption cases like used > total
size_t block_store_get_free_blocks(const block_store_t *const bs)
{
    if (!bs || !bs->fbm) return SIZE_MAX;

    size_t used = bitmap_total_set(bs->fbm); // number of 1-bits
    if (BLOCK_STORE_NUM_BLOCKS >= used) {
        return BLOCK_STORE_NUM_BLOCKS - used;
    } else {
        return SIZE_MAX; // fbm is inconsistent
    }
}

// report total user adressable blokcs
size_t block_store_get_total_blocks()
{
    return BLOCK_STORE_NUM_BLOCKS;
}

// read exactly one block into 'buffer'
// only allowed if block is valid, not an fbm block, and currently allocated
size_t block_store_read(const block_store_t *const bs, const size_t block_id, void *buffer)
{
    if (!bs || !bs->fbm || !buffer) return 0;       // bad inputs
    if (!IN_RANGE(block_id)) return 0;              // invalid id
    if (IS_FBM_BLOCK(block_id)) return 0;           // not user data
    if (!bitmap_test(bs->fbm, block_id)) return 0;  // not allocated

    // copy out 64 bytes from device -> user buffer
    memcpy(buffer, bs_block_ptr(bs, block_id), BLOCK_SIZE_BYTES);
    return BLOCK_SIZE_BYTES;
}

// write exactly one block from 'buffer'
// same guards as read
size_t block_store_write(block_store_t *const bs, const size_t block_id, const void *buffer)
{
    if (!bs || !bs->fbm || !buffer) return 0;       // bad inputs
    if (!IN_RANGE(block_id)) return 0;              // invalid id
    if (IS_FBM_BLOCK(block_id)) return 0;           // not user data
    if (!bitmap_test(bs->fbm, block_id)) return 0;  // not allocated

    // copy in 64 bytes from user buffer -> device
    memcpy(bs_block_ptr(bs, block_id), buffer, BLOCK_SIZE_BYTES);
    return BLOCK_SIZE_BYTES;
}

// load a previously serialized device from disk (exactly 128 KiB)
// then rebuild the fbm overlay on top of the loaded bytes
block_store_t *block_store_deserialize(const char *const filename)
{
    if (!filename) return NULL;

    int fd = open(filename, O_RDONLY);      // open for reading
    if (fd < 0) return NULL;                // errno set by open

    block_store_t *bs = (block_store_t *)calloc(1, sizeof(block_store_t));
    if (!bs) { close(fd); return NULL; }

    bs->data = (uint8_t *)malloc(BLOCK_STORE_NUM_BYTES);
    if (!bs->data) { free(bs); close(fd); return NULL; }

    // read loop that handles short reads
    ssize_t total = 0;
    while (total < (ssize_t)BLOCK_STORE_NUM_BYTES) {
        // read into 'data + total' for the remaining bytes
        ssize_t n = read(fd, bs->data + total, BLOCK_STORE_NUM_BYTES - total);
        if (n < 0) {
            // keep errno (so caller can inspect), then clean up
            int saved = errno;
            free(bs->data);
            free(bs);
            close(fd);
            errno = saved;
            return NULL;
        }
        if (n == 0) break; // hit EOF early -> wrong sized file
        total += n;        // accumulate how much we’ve read
    }
    close(fd);

    if (total != (ssize_t)BLOCK_STORE_NUM_BYTES) {
        // file size mismatch -> not our device image
        free(bs->data);
        free(bs);
        errno = EINVAL;    // signal "invalid argument/data"
        return NULL;
    }

    // rebuild the overlay so the fbm views the bytes we just loaded
    uint8_t *fbm_region = bs_block_ptr(bs, BITMAP_START_BLOCK);
    bs->fbm = bitmap_overlay(BITMAP_SIZE_BITS, fbm_region);
    if (!bs->fbm) {
        free(bs->data);
        free(bs);
        return NULL;
    }

    // the loaded fbm already encodes which blocks are used/free
    return bs;
}

// dump the entire 128 KiB device to disk (overwrite target file)
// fbm bytes are already inside 'data' because of the overlay design
size_t block_store_serialize(const block_store_t *const bs, const char *const filename)
{
    if (!bs || !bs->fbm || !filename) return 0;

    int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0666); // rw-rw-rw-
    if (fd < 0) return 0;

    // write loop that handles partial writes
    ssize_t total = 0;
    while (total < (ssize_t)BLOCK_STORE_NUM_BYTES) {
        // write from 'data + total' the remaining bytes
        ssize_t n = write(fd, bs->data + total, BLOCK_STORE_NUM_BYTES - total);
        if (n <= 0) {
            int saved = errno;
            close(fd);
            errno = saved;
            return 0;
        }
        total += n;  // accumulate how much weve written
    }

    if (close(fd) < 0) {
        return 0;    // close failed
    }
    return (size_t)total; // should be 128 * 1024
}