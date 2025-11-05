#include "../include/debug.h"

#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// protected function, that only this .c can use
int comparator_func(const void *a, const void *b) {
    // mixed a pointer/int. you cant do that
    return (int)*(const uint16_t *)a - (int)*(const uint16_t *)b;
}

bool terrible_sort(uint16_t *data_array, const size_t value_count) {
    // usual checks and balances
    if(data_array == NULL || value_count == 0){
        return false;
    }
    // not sure if it was a typo but you are assigning malloc here not '*='
    // also declare a pointer
    uint16_t *sorting_array = (uint16_t *)malloc(value_count * sizeof(*data_array));
    // need to handle malloc failure
    if(!sorting_array){
        return false;
    }
    // copy input into temp buffer
    // also use size_t to match value_count
    for (size_t i = 0; i < value_count; ++i) { // missed a semicolon
        sorting_array[i] = data_array[i];
    }

    // "sizeof(sorting_array)/sizeof(uint16_t)" is wrong for a pointer
    qsort(sorting_array, value_count, sizeof *sorting_array, comparator_func); // another missed semicolon

    bool sorted = true;
    // stop at i + 1 < value_count to avoid out of bounds
    for (int i = 0; i + 1 < value_count; ++i) {
        // avoid out of bounds and allow duplicates
        if(!(sorting_array[i] <= sorting_array[i+1])){
            sorted = false;
            break;
        }
    }

    if (sorted) {
        // data_array and sorting_array reversed
        // dereferenced data_array, and size was in elements not bytes
        memcpy(data_array, sorting_array, value_count * sizeof *sorting_array);
    }
    // free the temp buffer to prevent memory leak
    free(sorting_array);
    return sorted;
}

