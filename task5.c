#include <stdio.h>
#include <stdint.h>
#include <limits.h>

typedef enum{
    STATUS_OK,
    STATUS_ERROR_VALUE,
    STATUS_ERROR_NULL,
    STATUS_ERROR_FILE,
    STATUS_ERROR_MEMORY,
    STATUS_ERROR_OVERFLOW,
}Status;

Status str_len(const char *str, size_t *result){
    if(str == NULL || result == NULL){
        return STATUS_ERROR_NULL;
    }
    size_t len = 0;
    while(str[len] != '\0'){
        if(len == SIZE_MAX){
            return STATUS_ERROR_OVERFLOW;
        }
        len++;
    }
    *result = len;
    return STATUS_OK;
}

typedef struct{
    size_t id;
    char *name;
    char *second_name;
    char *group;
    unsigned int *marks;
}