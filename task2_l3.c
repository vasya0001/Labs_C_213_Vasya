#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>

#define LINE_SIZE 128
#define MAX_MINUTE 1439   /* 23:59 */

typedef enum{
    STATUS_OK,
    STATUS_ERROR_MEMORY,
    STATUS_ERROR_VALUE,
    STATUS_ERROR_NULL,
    STATUS_ERROR_FILE
}Status;

/* Заявка: id доклада, время начала и окончания в минутах от полуночи */
typedef struct{
    size_t id;
    int start;
    int finish;
} Talk;

//всромогательная для qsort по id
int compare_by_id(const void *a, const void *b){
    const Talk *x = (const Talk *)a;
    const Talk *y = (const Talk *)b;
    return (x->id > y->id) - (x->id < y->id);
}

//вспомогательная qsort по времени
int compare_by_finish(const void *a, const void *b){
    const Talk *x = (const Talk *)a;
    const Talk *y = (const Talk *)b;
    if(x->finish != y->finish){
        return (x->finish > y->finish) - (x->finish < y->finish);
    }
    return (x->start < y->start) - (x->start > y->start);
}


/*
Определяет максимальное количество докладов, которые можно
провести в halls залах без пересечений внутри залаи сортируем доклады по времени окончания и берем каждый доклад,
 если есть зал, свободный к его началу; из подходящих залов выбираем тот,
 что освободился позже всех*/

Status max_talks(const Talk *talks, size_t count, size_t halls, size_t *result){
    if(talks == NULL || result == NULL){
        return STATUS_ERROR_NULL;
    }
    if(count == 0 || halls == 0){
        return STATUS_ERROR_VALUE;
    }
    for(size_t i = 0; i < count; i++){
        if(talks[i].id == 0 || talks[i].start < 0 || talks[i].finish > MAX_MINUTE ||
           talks[i].start >= talks[i].finish){
            return STATUS_ERROR_VALUE;
        }
    }
    if(count > SIZE_MAX / sizeof(Talk)){
        return STATUS_ERROR_MEMORY;
    }
    Talk *sorted = malloc(count * sizeof(*sorted));
    if(sorted == NULL){
        return STATUS_ERROR_MEMORY;
    }
    for(size_t i = 0; i < count; i++){
        sorted[i] = talks[i];
    }
    /* id должны быть уникальными */
    qsort(sorted, count, sizeof(*sorted), compare_by_id);
    for(size_t i = 1; i < count; i++){
        if(sorted[i].id == sorted[i - 1].id){
            free(sorted);
            return STATUS_ERROR_VALUE;
        }
    }
    qsort(sorted, count, sizeof(*sorted), compare_by_finish);
    /* залов больше, чем докладов, не нужно */
    if(halls > count){
        halls = count;
    }
    if(halls > SIZE_MAX / sizeof(int)){
        free(sorted);
        return STATUS_ERROR_MEMORY;
    }
    int *free_at = malloc(halls * sizeof(*free_at));   /* когда зал освободится */
    if(free_at == NULL){
        free(sorted);
        return STATUS_ERROR_MEMORY;
    }
    for(size_t h = 0; h < halls; h++){
        free_at[h] = 0;
    }
    size_t done = 0;
    for(size_t i = 0; i < count; i++){
        int found = 0;
        size_t best = 0;
        for(size_t h = 0; h < halls; h++){
            if(free_at[h] <= sorted[i].start && (!found || free_at[h] > free_at[best])){
                found = 1;
                best = h;
            }
        }
        if(found){
            free_at[best] = sorted[i].finish;
            done++;
        }
    }
    free(free_at);
    free(sorted);
    *result = done;
    return STATUS_OK;
}

//Читает одну строку из stdin без '\n'
Status read_line(char *buf, size_t size){
    if(buf == NULL){
        return STATUS_ERROR_NULL;
    }
    if(fgets(buf, (int)size, stdin) == NULL){
        return STATUS_ERROR_FILE;
    }
    size_t len = strlen(buf);
    if(len > 0 && buf[len - 1] == '\n'){
        buf[len - 1] = '\0';
        len--;
        if(len > 0 && buf[len - 1] == '\r'){
            buf[len - 1] = '\0';
        }
        return STATUS_OK;
    }
    if(feof(stdin)){
        return STATUS_OK;   /* последняя строка без перевода строки */
    }
    int c = 0;
    while((c = getchar()) != '\n' && c != EOF){
    }
    return STATUS_ERROR_VALUE;
}

/* Строка -> положительное целое */
Status parse_positive(const char *str, size_t *result){
    if(str == NULL || result == NULL){
        return STATUS_ERROR_NULL;
    }
    if(str[0] == '\0'){
        return STATUS_ERROR_VALUE;
    }
    size_t value = 0;
    for(size_t i = 0; str[i] != '\0'; i++){
        if(str[i] < '0' || str[i] > '9'){
            return STATUS_ERROR_VALUE;
        }
        size_t digit = (size_t)(str[i] - '0');
        if(value > (SIZE_MAX - digit) / 10){
            return STATUS_ERROR_VALUE;
        }
        value = value * 10 + digit;
    }
    if(value == 0){
        return STATUS_ERROR_VALUE;
    }
    *result = value;
    return STATUS_OK;
}

/* Строка "HH:MM" -> минуты от полуночи*/
Status parse_time(const char *str, int *minutes){
    if(str == NULL || minutes == NULL){
        return STATUS_ERROR_NULL;
    }
    if(strlen(str) != 5 || str[2] != ':'){
        return STATUS_ERROR_VALUE;
    }
    if(!isdigit((unsigned char)str[0]) || !isdigit((unsigned char)str[1]) ||
       !isdigit((unsigned char)str[3]) || !isdigit((unsigned char)str[4])){
        return STATUS_ERROR_VALUE;
    }
    int hours = (str[0] - '0') * 10 + (str[1] - '0');
    int mins = (str[3] - '0') * 10 + (str[4] - '0');
    if(hours > 23 || mins > 59){
        return STATUS_ERROR_VALUE;
    }
    *minutes = hours * 60 + mins;
    return STATUS_OK;
}

int main(void){
    char line[LINE_SIZE];
    size_t n = 0;
    size_t k = 0;
    size_t answer = 0;
    Talk *talks = NULL;
    Status status = read_line(line, sizeof(line));

    /* первая строка: n и k */
    if(status == STATUS_OK){
        char t1[32];
        char t2[32];
        char extra[32];
        int cnt = sscanf(line, "%31s %31s %31s", t1, t2, extra);
        if(cnt != 2){
            status = STATUS_ERROR_VALUE;
        }
        else{
            status = parse_positive(t1, &n);
            if(status == STATUS_OK){
                status = parse_positive(t2, &k);
            }
        }
    }
    if(status == STATUS_OK){
        if(n > SIZE_MAX / sizeof(*talks)){
            status = STATUS_ERROR_MEMORY;
        }
        else{
            talks = malloc(n * sizeof(*talks));
            if(talks == NULL){
                status = STATUS_ERROR_MEMORY;
            }
        }
    }
    /* n строк: id start_time finish_time */
    for(size_t i = 0; i < n && status == STATUS_OK; i++){
        status = read_line(line, sizeof(line));
        if(status != STATUS_OK){
            break;
        }
        char t_id[32];
        char t_start[32];
        char t_finish[32];
        char extra[32];
        int cnt = sscanf(line, "%31s %31s %31s %31s", t_id, t_start, t_finish, extra);
        if(cnt != 3){
            status = STATUS_ERROR_VALUE;
            break;
        }
        status = parse_positive(t_id, &talks[i].id);
        if(status == STATUS_OK){
            status = parse_time(t_start, &talks[i].start);
        }
        if(status == STATUS_OK){
            status = parse_time(t_finish, &talks[i].finish);
        }
    }
    if(status == STATUS_OK){
        status = max_talks(talks, n, k, &answer);
    }
    free(talks);

    switch(status){
        case STATUS_OK:
            printf("%zu\n", answer);
            return 0;
        case STATUS_ERROR_MEMORY:
            fprintf(stderr, "Ошибка: не хватает памяти\n");
            break;
        case STATUS_ERROR_VALUE:
            fprintf(stderr, "Ошибка: некорректные входные данные\n");
            break;
        case STATUS_ERROR_NULL:
            fprintf(stderr, "Ошибка: пустой указатель\n");
            break;
        case STATUS_ERROR_FILE:
            fprintf(stderr, "Ошибка: не удалось прочитать данные (неожиданный конец ввода)\n");
            break;
    }
    return 1;
}