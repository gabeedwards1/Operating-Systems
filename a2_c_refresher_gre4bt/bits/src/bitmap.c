#include "../include/bitmap.h"

// data is an array of uint8_t and needs to be allocated in bitmap_create
//      and used in the remaining bitmap functions. You will use data for any bit operations and bit logic
// bit_count the number of requested bits, set in bitmap_create from n_bits
// byte_count the total number of bytes the data contains, set in bitmap_create


bitmap_t *bitmap_create(size_t n_bits)
{
    // require at least 1 bit
    if(n_bits == 0){
        return NULL;
    }
    // compute number of bytes needed rounding up
    size_t bytes = n_bits / 8;
    if((n_bits % 8) != 0){
        bytes += 1; // add one extra for leftover bytes
    }
    // allocate the bitmap struct
    bitmap_t *bm = (bitmap_t *)malloc(sizeof(bitmap_t));
    if(bm == NULL){
        return NULL;
    }
    // allocate zeroed storage for the bits
    bm -> data = (uint8_t *)calloc(bytes, sizeof(uint8_t));
    if(bm -> data == NULL){
        free(bm);
        return NULL;
    }
    bm->bit_count = n_bits;
    bm->byte_count = bytes;
    return bm;
}

bool bitmap_set(bitmap_t *const bitmap, const size_t bit)
{
	// validate
    if(bitmap == NULL || bitmap-> data == NULL){
        return false;
    }
    // bit index must be within valid range 0 - bit count
    if(bit >= bitmap->bit_count){
        return false;
    }
    // locate target byte and the bit position within that byte
    size_t byte_index = bit / 8; // which byte holds this bit
    size_t bit_offset = bit % 8; // which bit 0-7 inside that byte
    // ensure computed byte index is in bounds
    if(byte_index >= bitmap->byte_count){
        return false;
    }
    // build a mask with the target bit set and OR it into the byte
    uint8_t mask = (uint8_t)(1u << bit_offset);
    bitmap->data[byte_index] |= mask;
    return true;
}

bool bitmap_reset(bitmap_t *const bitmap, const size_t bit)
{
    // validate
    if(bitmap == NULL || bitmap->data == NULL){
        return false;
    }
    // bit index must be within range
    if(bit >= bitmap->bit_count){
        return false;
    }
    // identify the target byte and bit position
    size_t byte_index = bit / 8;
    size_t bit_offset = bit % 8;
    // more safety measure
    if(byte_index >= bitmap->byte_count){
        return false;
    }
    // clear the bit
    uint8_t mask = (uint8_t)(1u << bit_offset);
    bitmap->data[byte_index] &= (uint8_t)~mask; // invert the mask
    return true;
}

bool bitmap_test(const bitmap_t *const bitmap, const size_t bit)
{
    if(bitmap == NULL || bitmap->data == NULL){
        return false;
    }
    // bit index must be within range
    if(bit >= bitmap->bit_count){
        return false;
    }
    // identify the target byte and bit position
    size_t byte_index = bit / 8;
    size_t bit_offset = bit % 8;
    // more safety measure
    if(byte_index >= bitmap->byte_count){
        return false;
    }
    // build the mask and test the bit
    uint8_t mask = (uint8_t)(1u << bit_offset);
    return (bitmap->data[byte_index] & mask) != 0u;
}

size_t bitmap_ffs(const bitmap_t *const bitmap)
{
    // Validate input
    if (bitmap == NULL || bitmap->data == NULL || bitmap->bit_count == 0) {
        return SIZE_MAX; // error
    }
    const size_t total_bits = bitmap->bit_count;
    for (size_t byte_index = 0; byte_index < bitmap->byte_count; ++byte_index) {
        uint8_t byte = bitmap->data[byte_index];
        if (byte == 0u) {
            continue; // no bits set in this byte
        }
        // How many valid bits remain starting at this byte?
        size_t bit_base = byte_index * 8;
        if (bit_base >= total_bits) {
            break; // beyond declared bit_count
        }
        size_t remaining_bits = total_bits - bit_base;
        size_t bits_to_check = remaining_bits < 8 ? remaining_bits : 8;
        // Mask off any bits beyond bit_count in the last (partial) byte
        if (bits_to_check < 8) {
            uint8_t mask = (uint8_t)((1u << bits_to_check) - 1u);
            byte &= mask;
            if (byte == 0u) {
                continue; // nothing set within valid range
            }
        }
        // Find first set bit within this byte (LSB-first)
        for (size_t bit_offset = 0; bit_offset < bits_to_check; ++bit_offset) {
            if (byte & (uint8_t)(1u << bit_offset)) {
                return bit_base + bit_offset; // 0-based bit index
            }
        }
    }
    return SIZE_MAX; // not found
}

size_t bitmap_ffz(const bitmap_t *const bitmap)
{
    // validate input
    if (bitmap == NULL || bitmap->data == NULL || bitmap->bit_count == 0) {
        return SIZE_MAX;
    }
    const size_t total_bits = bitmap->bit_count;
    // scan each byte in data
    for(size_t byte_index = 0; byte_index < bitmap->byte_count; ++byte_index){
        uint8_t byte = bitmap->data[byte_index];
        size_t bit_base = byte_index * 8;
        if(bit_base >= total_bits) {
            break; // beyong declared bit count
        }
        // determine how many valid bits are in this byte
        size_t remaining_bits = total_bits - bit_base;
        size_t bits_to_check = 8;
        if(remaining_bits < 8){
            bits_to_check = remaining_bits;
        }
        // in the final byte mark bits beyond bit count as 1 so they arent seen as zeros
        if(bits_to_check < 8){
            uint8_t valid_mask = (uint8_t)((1u << bits_to_check) - 1u);
            byte |= (uint8_t) ~valid_mask;
        }
        // if all bits are 1 no zero here
        if(byte == 0xFFu){
            continue;
        }
        // find the first zero
        // invert and find first set bit
        uint8_t inv = (uint8_t)~byte;
        for(size_t bit_offset = 0; bit_offset < 8; ++bit_offset){
            if(inv &(uint8_t)(1u << bit_offset)){
                return bit_base + bit_offset; // 0 based index of first zero bit
            }
        }
    }
    return SIZE_MAX;
}

bool bitmap_destroy(bitmap_t *bitmap)
{
    // check for null
    if(bitmap == NULL){
        return false;
    }
    // free the data buffer
    if(bitmap->data != NULL){
        free(bitmap->data);
        bitmap->data = NULL;
    }
    // free bitmap struct
    free(bitmap);
    // success
    return true;
}
