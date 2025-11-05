#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>


#include "../include/error_handling.h"

int create_blank_records(Record_t **records, const size_t num_records)
{
	// check params
	if(records == NULL || *records != NULL || num_records ==0) return -1;
	
	// return -2 on malloc failure
	*records = (Record_t*) malloc(sizeof(Record_t) * num_records);
	if(*records == NULL) return -2;
	memset(*records,0,sizeof(Record_t) * num_records);
	return 0;	
}

int read_records(const char *input_filename, Record_t *records, const size_t num_records) 
{
	// check params
	if(input_filename == NULL || records == NULL || num_records == 0) return -1;
	// return -2 if it cant be opened
	int fd = open(input_filename, O_RDONLY);
	if(fd < 0){
		return -2;
	}
	// read exactly num_records
	for(size_t i = 0; i < num_records; ++i){
		ssize_t got = read(fd, &records[i], sizeof(Record_t));
		if(got != (ssize_t)sizeof(Record_t)){
			// clsoe before returning error
			close(fd);
			return -3;
		}
	}
	close(fd);
	return 0;
}

int create_record(Record_t **new_record, const char* name, int age)
{
	// out param must exist and point to null
	if(new_record == NULL || *new_record != NULL) {return -1;}

	// name must be valid and not empty or newline
	if(name == NULL || name[0] == '\0' || name[0] == '\n') {return -1;}

	// check if name length is within bounds
	if(strlen(name) >= MAX_NAME_LEN) {return -1;}
	
	// age must be [1,200]
	if(age < 1 || age > 200) {return -1;}
	
	// allocate record
	Record_t *rec = (Record_t *)malloc(sizeof(Record_t));
	if(rec == NULL) {return -2;}

	// fill fields
	memset(rec, 0, sizeof(Record_t));
	// copy up to MAX_NAME_LEN - 1 bytes
	strncpy((char*)rec->name, name, MAX_NAME_LEN -1);
	rec->name[MAX_NAME_LEN - 1] = '\0';	
	rec->age = (uint32_t)age; // set the age
	// return allocated record through output
	*new_record = rec;
	return 0;

}
