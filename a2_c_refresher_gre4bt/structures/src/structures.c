#include "../include/structures.h"
#include <stdio.h>

int compare_structs(sample_t* a, sample_t* b)
{
	// check for null pointers
	if(a == NULL || b == NULL) return 0;
	// compare all the members of the struct
	if(a -> a == b->a && a->b == b->b && a->c == b->c) return 1;
	return 0;
}

void print_alignments()
{
	printf("Alignment of int is %zu bytes\n",__alignof__(int));
	printf("Alignment of double is %zu bytes\n",__alignof__(double));
	printf("Alignment of float is %zu bytes\n",__alignof__(float));
	printf("Alignment of char is %zu bytes\n",__alignof__(char));
	printf("Alignment of long long is %zu bytes\n",__alignof__(long long));
	printf("Alignment of short is %zu bytes\n",__alignof__(short));
	printf("Alignment of structs are %zu bytes\n",__alignof__(fruit_t));
}

int sort_fruit(const fruit_t* a,int* apples,int* oranges, const size_t size)
{
	// normal param checks
	if(a == NULL || apples == NULL || oranges == NULL || size == 0) return -1;
	// init counters
	*apples = 0;
	*oranges = 0;
	for(size_t i = 0; i < size; i++){
		if(IS_APPLE(&a[i])){
			(*apples)++;
		} else if (IS_ORANGE(&a[i])){
			(*oranges)++;
		} else{
			return -1; // unknown type
		}
	}
	return (int)size;
}

int initialize_array(fruit_t* a, int apples, int oranges)
{
	// check params
	if(a == NULL) return -1;
	// check for negative values
	if(apples < 0 || oranges < 0) return -1;
	int index = 0;
	// init apples
	for(int i = 0; i < apples; i++){
		a[index].type = APPLE;
		// clear padding
		for(int j = 0; j < (int)sizeof(a[i].padding); j++){
			a[i].padding[j] = 0;
		}
		index++;
	}
	// init oranges
	for(int i = 0; i < oranges; i++){
		a[index].type = ORANGE;
		// clear padding
		for(int j = 0; j < (int)sizeof(a[i].padding); j++){
			a[i].padding[j] =0;
		}
		index++;
	}
	return 0;
}

int initialize_orange(orange_t* a)
{
	// param check
	if (a == NULL) return -1;
	// init struct
	a->type = ORANGE;
	a->weight = 0;
	a->peeled = 0;
	return 0;

}

int initialize_apple(apple_t* a)
{
	// param check
	if(a == NULL) return -1;
	// init struct
	a->type = APPLE;
	a->weight = 0;
	a->worms = 0;
	return 0;
}
