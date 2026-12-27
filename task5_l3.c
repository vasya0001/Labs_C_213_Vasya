#include <stdio.h>
#include <stdint.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

typedef enum{
    STATUS_OK,
    STATUS_ERROR_VALUE,
    STATUS_ERROR_NULL,
    STATUS_ERROR_FILE,
    STATUS_ERROR_MEMORY,
    STATUS_ERROR_OVERFLOW,
}Status;

#define MAX_INPUT 1024
#ifndef MARKS_COUNT
#define MARKS_COUNT 5
#endif

enum{
    MENU_EXIT,
    MENU_FIND_ID,
    MENU_FIND_SECOND_NAME,
    MENU_FIND_NAME,
    MENU_FIND_GROUP,
    MENU_SORT_ID,
    MENU_SORT_SECOND_NAME,
    MENU_SORT_NAME,
    MENU_SORT_GROUP,
    MENU_PRINT_ALL,
    MENU_TRACE_ID,
    MENU_TRACE_ABOVE,
    MENU_LAST = MENU_TRACE_ABOVE
};

typedef enum{
    FIELD_SECOND_NAME,
    FIELD_NAME,
    FIELD_GROUP
}StringField;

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
    unsigned char *marks;
} Student;


void free_students(Student *array, size_t count){
    if(array == NULL){
        return;
    }
    for(size_t i = 0; i < count; i++){
        free(array[i].name);
        free(array[i].second_name);
        free(array[i].group);
        free(array[i].marks);
    }
    free(array);
}

//единая очистка при ошибке
static Status fail(Status status, FILE *in, Student *array, size_t count, Student *unit, char *string){
    fclose(in);
    free_students(array, count);
    free(unit->name);
    free(unit->second_name);
    free(unit->group);
    free(unit->marks);
    free(unit);
    free(string);
    return status;
}

Status read_student(const char *filename, Student **array, size_t *count){
    if(filename == NULL || array == NULL || count == NULL){
        return STATUS_ERROR_NULL;
    }
    FILE *in = fopen(filename, "r");
    if(in == NULL){
        return STATUS_ERROR_FILE;
    }
    //память под массив
    size_t array_count = 0;
    size_t array_mem = 16;
    Student *array_students = malloc(array_mem * sizeof(*array_students));
    if(array_students == NULL){
        fclose(in);
        return STATUS_ERROR_MEMORY;
    }
    //память под элемент массива
    Student *unit = malloc(sizeof(*unit));
    if(unit == NULL){
        fclose(in);
        free(array_students);
        return STATUS_ERROR_MEMORY;
    }
    *unit = (Student){0};   
    //память под строку
    size_t string_count = 0;
    size_t string_mem = 16;
    char *string = malloc(string_mem * sizeof(*string));
    if(string == NULL){
        free(unit);
        free(array_students);
        fclose(in);
        return STATUS_ERROR_MEMORY;
    }
    //счетчики для прохода
    size_t empty = 1;
    size_t id = 0;
    size_t name = 0;
    size_t second_name = 0;
    size_t group = 0;
    size_t marks = 0;
    int c = 0;
    int finished = 0;   
    while(!finished){   
        c = fgetc(in);
        if(c == EOF){
            if(ferror(in)){
                return fail(STATUS_ERROR_FILE, in, array_students, array_count, unit, string);
            }
            c = '\n';
            finished = 1;
        }
        //переполнение масива
        if(array_count == array_mem){
            //переполнние sizemax
            if(array_mem > SIZE_MAX / 2 / sizeof(Student)){
                return fail(STATUS_ERROR_OVERFLOW, in, array_students, array_count, unit, string);
            }
            array_mem *= 2;
            Student *tmp = realloc(array_students, array_mem * sizeof(*tmp));
            if(tmp == NULL){
                return fail(STATUS_ERROR_MEMORY, in, array_students, array_count, unit, string);
            }
            array_students = tmp;
        }
        //переполнение строки
        if(string_mem == string_count){   
            if(string_mem > SIZE_MAX / 2){   
                return fail(STATUS_ERROR_OVERFLOW, in, array_students, array_count, unit, string);
            }
            string_mem *= 2;
            char *tmp2 = realloc(string, string_mem * sizeof(*tmp2));   
            if(tmp2 == NULL){
                return fail(STATUS_ERROR_MEMORY, in, array_students, array_count, unit, string);
            }
            string = tmp2;  
        }

        if(c == '\r'){
            continue;
        }
        if(c == '\n'){
            //пустая строка
            if(id == 0){
                continue;
            }
            if(id != 2 || name != 2 || second_name != 2 || group != 2 || marks != 5){
                return fail(STATUS_ERROR_VALUE, in, array_students, array_count, unit, string);
            }
            array_students[array_count++] = *unit;
            *unit = (Student){0};
            empty = 1;
            id = 0;
            name = 0;
            second_name = 0;
            group = 0;
            marks = 0;
            string_count = 0;
            continue;
        }
        //пробелы перед id
        if((c == '\t' || c == ' ') && empty == 1 && id == 0){
            continue;
        }
        //зашли на id
        if((c >= '0' && c <= '9') && empty == 1 && id == 0){
            empty = 0;   
            id = 1;
            string[string_count++] = (char)c;
            continue;
        }
        //иду по id
        if((c >= '0' && c <= '9') && empty ==0 && id == 1){
            string[string_count++] = (char)c;
            continue;
        }
        //вышли из id
        if((c == '\t'|| c == ' ') && empty == 0 && id == 1 && second_name == 0){
            empty = 1;
            size_t id_result = 0;
            for(size_t i = 0; i< string_count;i++){
                size_t id_digit = string[i] - '0';
                if (id_result > (INT_MAX - id_digit) / 10) {
                    return fail(STATUS_ERROR_OVERFLOW, in, array_students, array_count, unit, string);
                }
                id_result = id_result * 10 + id_digit;
            }
            unit -> id = id_result;
            string_count = 0;
            id = 2;
            continue;
        }
        //идем перед именем
        if((c == '\t'|| c == ' ') && empty == 1 && id == 2 && name == 0){   
            continue;
        }
        //наступили на имя
        if(((c >= 'a'&& c <= 'z') || (c >= 'A' && c <= 'Z')) && empty == 1 && id ==2 && name == 0){   
            empty = 0;
            name = 1;
            string[string_count++] = (char)c;
            continue;
        }
        //идем по имени
        if(((c >='a' && c <= 'z') || (c >= 'A' && c <='Z')) && empty == 0 && name == 1 && id == 2){
            string[string_count++] = (char)c;
            continue;
        }
        //конец имени
        if((c == '\t' || c == ' ') && empty == 0 && name == 1 && id == 2){
            empty = 1;
            char *name_word = malloc((string_count + 1) * sizeof(*name_word));
            if(name_word == NULL){
                return fail(STATUS_ERROR_MEMORY, in, array_students, array_count, unit, string);
            }
            for(size_t i = 0; i<string_count;i++){
                name_word[i] = string[i];
            }
            name_word[string_count] = '\0';
            unit -> name = name_word;
            string_count = 0;
            name = 2;
            continue;
        }
        //перед фамилией
        if((c == '\t' || c == ' ') && empty == 1 && name == 2){
            continue;
        }
        //нащди фамилию
        if(((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) && empty == 1 && name == 2 && second_name == 0){
            empty = 0;
            string[string_count++] = (char)c;
            second_name = 1;
            continue;
        }
        //идем по фамилии
        if(((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) && empty == 0 && name == 2 && second_name == 1){
            string[string_count++] = (char)c;
            continue;
        }
        //фамилия закончилась
        if((c == '\t' || c == ' ') && empty == 0 && second_name == 1 && name == 2){   
            empty = 1;
            char *word_second_name = malloc((string_count + 1) * sizeof(*word_second_name));
            if(word_second_name == NULL){
                return fail(STATUS_ERROR_MEMORY, in, array_students, array_count, unit, string);
            }
            for(size_t i = 0;i< string_count;i++){
                word_second_name[i] = string[i];
            }
            word_second_name[string_count] = '\0';
            unit -> second_name = word_second_name;
            string_count = 0;
            second_name = 2;
            continue;
        }
        //пропуски перед группой
        if((c == '\t' || c == ' ') && empty == 1 && second_name == 2 && group == 0){
            continue;
        }
        //группа
        if((c != '\t' && c != ' ' && c != '\r' && c != '\n' && c > ' ') && empty == 1 && second_name == 2 && group == 0){
            empty = 0;
            group = 1;
            string[string_count++] = (char)c;
            continue;
        }
        if((c != '\t' && c != ' ' && c != '\r' && c != '\n' && c > ' ') && empty == 0 && second_name == 2 && group == 1){
            string[string_count++] = (char)c;
            continue;
        }
        //конец группы
        if((c == '\t' || c == ' ') && empty == 0 && group == 1 && second_name == 2){
            empty = 1;
            char *word_group = malloc((string_count + 1) * sizeof(*word_group));
            if(word_group == NULL){
                return fail(STATUS_ERROR_MEMORY, in, array_students, array_count, unit, string);
            }
            for(size_t i = 0; i < string_count; i++){
                word_group[i] = string[i];
            }
            word_group[string_count] = '\0';
            unit ->group = word_group;
            string_count = 0;
            group = 2;
            continue;
        }
        //перед отметками
        if((c == '\t' || c == ' ') && empty == 1 && group == 2 && marks == 0){   
            continue;
        }
        //нашли первую отметку
        if((c >= '1' && c <= '5') && empty == 1 && group == 2 && marks == 0){
            empty = 0;
            marks = 1;
            string[string_count++] = (char)c;
            continue;
        }
        //между первой и второй
        if((c == '\t' || c == ' ') && empty == 0 && group == 2 && marks == 1){
            empty = 1;
            continue;
        }
        //вторая
        if((c >= '1' && c <= '5') && empty == 1 && group == 2 && marks == 1){
            empty = 0;
            marks = 2;
            string[string_count++] = (char)c;
            continue;
        }
        //между второй и 3
        if((c == '\t' || c == ' ') && empty == 0 && group == 2 && marks == 2){
            empty = 1;
            continue;
        }
        //нашли 3
        if((c >= '1' && c <= '5') && empty == 1 && group == 2 && marks == 2){
            empty = 0;
            marks = 3;
            string[string_count++] = (char)c;
            continue;
        }
        //между 3 и 4
        if((c == '\t' || c == ' ') && empty == 0 && group == 2 && marks == 3){
            empty = 1;
            continue;
        }
        //4
        if((c >= '1' && c <= '5') && empty == 1 && group == 2 && marks == 3){
            empty = 0;
            marks = 4;
            string[string_count++] = (char)c;
            continue;
        }
        //между 4 и 5
        if((c == '\t' || c == ' ') && empty == 0 && group == 2 && marks == 4){
            empty = 1;
            continue;
        }
        //5
        if((c >= '1' && c <= '5') && empty == 1 && group == 2 && marks == 4){
            empty = 0;
            marks = 5;
            string[string_count++] = (char)c;
            //выделяем память под массив отметок
            unsigned char *array_marks = malloc((string_count + 1) * sizeof(*array_marks));
            if(array_marks == NULL){
                return fail(STATUS_ERROR_MEMORY, in, array_students, array_count, unit, string);
            }
            for(size_t i = 0;i<string_count;i++){
                array_marks[i] = (unsigned char)(string[i] - '0');   
            }
            unit -> marks = array_marks;
            string_count = 0;
            continue;   
        }
        if((c == '\t' || c == ' ') && empty == 0 && group == 2 && marks == 5){
            empty = 1;
            continue;
        }
        //значит сюда попал недопустимый символ
        return fail(STATUS_ERROR_VALUE, in, array_students, array_count, unit, string);
    }
    //завершение функции
    free(unit);
    free(string);
    fclose(in);
    *array = array_students;
    *count = array_count;
    return STATUS_OK;
}



int compare_by_id(const void *a, const void *b){
    const Student *s1 = (const Student *)a;
    const Student *s2 = (const Student *)b;
    return (s1->id > s2->id) - (s1->id < s2->id);
}

int compare_by_second_name(const void *a, const void *b){
    const Student *s1 = (const Student *)a;
    const Student *s2 = (const Student *)b;
    return strcmp(s1->second_name, s2->second_name);
}

int compare_by_name(const void *a, const void *b){
    const Student *s1 = (const Student *)a;
    const Student *s2 = (const Student *)b;
    return strcmp(s1->name, s2->name);
}

int compare_by_group(const void *a, const void *b){
    const Student *s1 = (const Student *)a;
    const Student *s2 = (const Student *)b;
    return strcmp(s1->group, s2->group);
}

Status sort_students(Student *array, size_t count, int (*comparator)(const void *, const void *)){
    if(array == NULL || comparator == NULL){
        return STATUS_ERROR_NULL;
    }
    qsort(array, count, sizeof(*array), comparator);
    return STATUS_OK;
}


const char *status_message(Status status){
    switch(status){
        case STATUS_OK:
            return "Успешно";
        case STATUS_ERROR_VALUE:
            return "Некорректные данные";
        case STATUS_ERROR_NULL:
            return "Пустой указатель";
        case STATUS_ERROR_FILE:
            return "Ошибка работы с файлом или вводом";
        case STATUS_ERROR_MEMORY:
            return "Не хватает памяти";
        case STATUS_ERROR_OVERFLOW:
            return "Переполнение";
    }
    return "Неизвестная ошибка";
}

//считать средний балл стужента
Status student_average(const Student *student, double *result){
    if(student == NULL || student->marks == NULL || result == NULL){
        return STATUS_ERROR_NULL;
    }
    double sum = 0.0;
    for(size_t i = 0; i < MARKS_COUNT; i++){
        sum += student->marks[i];
    }
    *result = sum / MARKS_COUNT;
    return STATUS_OK;
}

//Средний балл за все экзамены по всем студентам
Status total_average(const Student *array, size_t count, double *result){
    if(array == NULL || result == NULL){
        return STATUS_ERROR_NULL;
    }
    if(count == 0){
        return STATUS_ERROR_VALUE;
    }
    double sum = 0.0;
    for(size_t i = 0; i < count; i++){
        double average = 0.0;
        Status status = student_average(&array[i], &average);
        if(status != STATUS_OK){
            return status;
        }
        sum += average;
    }
    *result = sum / (double)count;
    return STATUS_OK;
}

//нахождение все студентов с заданным id
Status find_by_id(const Student *array, size_t count, size_t id, size_t **result, size_t *found){
    if(array == NULL || result == NULL || found == NULL){
        return STATUS_ERROR_NULL;
    }
    size_t matches = 0;
    for(size_t i = 0; i < count; i++){
        if(array[i].id == id){
            matches++;
        }
    }
    if(matches == 0){
        *result = NULL;
        *found = 0;
        return STATUS_OK;
    }
    size_t *indices = malloc(matches * sizeof(*indices));
    if(indices == NULL){
        return STATUS_ERROR_MEMORY;
    }
    size_t pos = 0;
    for(size_t i = 0; i < count; i++){
        if(array[i].id == id){
            indices[pos++] = i;
        }
    }
    *result = indices;
    *found = matches;
    return STATUS_OK;
}

static const char *get_string_field(const Student *student, StringField field){
    switch(field){
        case FIELD_SECOND_NAME:
            return student->second_name;
        case FIELD_NAME:
            return student->name;
        case FIELD_GROUP:
            return student->group;
    }
    return NULL;
}

//Поиск всех студентов по фамилии / имени / группе 
Status find_by_string(const Student *array, size_t count, StringField field, const char *key, size_t **result, size_t *found){
    if(array == NULL || key == NULL || result == NULL || found == NULL){
        return STATUS_ERROR_NULL;
    }
    size_t matches = 0;
    for(size_t i = 0; i < count; i++){
        if(strcmp(get_string_field(&array[i], field), key) == 0){
            matches++;
        }
    }
    if(matches == 0){
        *result = NULL;
        *found = 0;
        return STATUS_OK;
    }
    size_t *indices = malloc(matches * sizeof(*indices));
    if(indices == NULL){
        return STATUS_ERROR_MEMORY;
    }
    size_t pos = 0;
    for(size_t i = 0; i < count; i++){
        if(strcmp(get_string_field(&array[i], field), key) == 0){
            indices[pos++] = i;
        }
    }
    *result = indices;
    *found = matches;
    return STATUS_OK;
}

//Студенты, чей средний балл выше среднего по всем
Status find_above_average(const Student *array, size_t count, double epsilon, size_t **result, size_t *found){
    if(array == NULL || result == NULL || found == NULL){
        return STATUS_ERROR_NULL;
    }
    if(epsilon < 0.0){
        return STATUS_ERROR_VALUE;
    }
    double total = 0.0;
    Status status = total_average(array, count, &total);
    if(status != STATUS_OK){
        return status;
    }
    size_t matches = 0;
    for(size_t i = 0; i < count; i++){
        double average = 0.0;
        status = student_average(&array[i], &average);
        if(status != STATUS_OK){
            return status;
        }
        if(average - total > epsilon){
            matches++;
        }
    }
    if(matches == 0){
        *result = NULL;
        *found = 0;
        return STATUS_OK;
    }
    size_t *indices = malloc(matches * sizeof(*indices));
    if(indices == NULL){
        return STATUS_ERROR_MEMORY;
    }
    size_t pos = 0;
    for(size_t i = 0; i < count; i++){
        double average = 0.0;
        status = student_average(&array[i], &average);
        if(status != STATUS_OK){
            free(indices);
            return status;
        }
        if(average - total > epsilon){
            indices[pos++] = i;
        }
    }
    *result = indices;
    *found = matches;
    return STATUS_OK;
}

//печатает одного студента целиком со всеми данным
Status print_student_full(FILE *out, const Student *student){
    if(out == NULL || student == NULL){
        return STATUS_ERROR_NULL;
    }
    if(fprintf(out, "%zu %s %s %s:", student->id, student->name, student->second_name, student->group) < 0){
        return STATUS_ERROR_FILE;
    }
    for(size_t i = 0; i < MARKS_COUNT; i++){
        if(fprintf(out, " %d", (int)student->marks[i]) < 0){
            return STATUS_ERROR_FILE;
        }
    }
    if(fprintf(out, "\n") < 0){
        return STATUS_ERROR_FILE;
    }
    return STATUS_OK;
}

//печатает всех студентов
Status print_students(FILE *out, const Student *array, size_t count){
    if(out == NULL || array == NULL){
        return STATUS_ERROR_NULL;
    }
    for(size_t i = 0; i < count; i++){
        Status status = print_student_full(out, &array[i]);
        if(status != STATUS_OK){
            return status;
        }
    }
    return STATUS_OK;
}
//печатает только найденных по списку индексов
Status print_found(FILE *out, const Student *array, const size_t *indices, size_t found){
    if(out == NULL || array == NULL || (indices == NULL && found > 0)){
        return STATUS_ERROR_NULL;
    }
    for(size_t i = 0; i < found; i++){
        Status status = print_student_full(out, &array[indices[i]]);
        if(status != STATUS_OK){
            return status;
        }
    }
    return STATUS_OK;
}
//записывает в файл фамилию, имя, группу и средний балл одного студента
Status write_student_info(FILE *out, const Student *student, double average){
    if(out == NULL || student == NULL){
        return STATUS_ERROR_NULL;
    }
    if(fprintf(out, "%s %s, группа %s, средний балл %.2f\n",
               student->second_name, student->name, student->group, average) < 0){
        return STATUS_ERROR_FILE;
    }
    return STATUS_OK;
}
//записывает в файл фамилии и имена студентов, чей балл выше среднего
Status write_above_average(FILE *out, const Student *array, const size_t *indices, size_t found){
    if(out == NULL || array == NULL || (indices == NULL && found > 0)){
        return STATUS_ERROR_NULL;
    }
    if(fprintf(out, "Студенты с баллом выше среднего:\n") < 0){
        return STATUS_ERROR_FILE;
    }
    if(found == 0){
        if(fprintf(out, "(таких нет)\n") < 0){
            return STATUS_ERROR_FILE;
        }
        return STATUS_OK;
    }
    for(size_t i = 0; i < found; i++){
        if(fprintf(out, "%s %s\n", array[indices[i]].second_name, array[indices[i]].name) < 0){
            return STATUS_ERROR_FILE;
        }
    }
    return STATUS_OK;
}

//читает строку с консоли
Status read_input_line(char *buf, size_t size){
    if(buf == NULL){
        return STATUS_ERROR_NULL;
    }
    if(size < 2 || size > INT_MAX){
        return STATUS_ERROR_VALUE;
    }
    if(fgets(buf, (int)size, stdin) == NULL){
        return STATUS_ERROR_FILE;
    }
    size_t len = 0;
    while(buf[len] != '\0' && buf[len] != '\n'){
        len++;
    }
    if(buf[len] == '\n'){
        buf[len] = '\0';
        if(len > 0 && buf[len - 1] == '\r'){
            buf[len - 1] = '\0';
        }
        return STATUS_OK;
    }
    if(feof(stdin)){
        return STATUS_OK;
    }
    int c = 0;
    while((c = getchar()) != '\n' && c != EOF){
    }
    return STATUS_ERROR_VALUE;
}

//превращает строку в число, проверяя, что в ней только цифры и нет переполнения
Status parse_size(const char *str, size_t *result){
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
            return STATUS_ERROR_OVERFLOW;
        }
        value = value * 10 + digit;
    }
    *result = value;
    return STATUS_OK;
}
//читает с консоли id
Status read_id(size_t *id){
    char buf[MAX_INPUT];
    Status status = read_input_line(buf, sizeof(buf));
    if(status != STATUS_OK){
        return status;
    }
    return parse_size(buf, id);
}

//читает слово и проверяет его
Status read_word(char *buf, size_t size, int latin_only){
    Status status = read_input_line(buf, size);
    if(status != STATUS_OK){
        return status;
    }
    if(buf[0] == '\0'){
        return STATUS_ERROR_VALUE;
    }
    for(size_t i = 0; buf[i] != '\0'; i++){
        unsigned char c = (unsigned char)buf[i];
        if(latin_only){
            if(!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))){
                return STATUS_ERROR_VALUE;
            }
        }
        else if(c <= ' '){
            return STATUS_ERROR_VALUE;
        }
    }
    return STATUS_OK;
}
//итает номер пункта меню и проверяет, что он в допустимом диапазоне
Status read_menu_choice(int *choice){
    if(choice == NULL){
        return STATUS_ERROR_NULL;
    }
    char buf[MAX_INPUT];
    size_t value = 0;
    Status status = read_input_line(buf, sizeof(buf));
    if(status == STATUS_OK){
        status = parse_size(buf, &value);
    }
    if(status == STATUS_OK && value > MENU_LAST){
        status = STATUS_ERROR_VALUE;
    }
    if(status == STATUS_OK){
        *choice = (int)value;
    }
    return status;
}

//печатает приглашение и сразу сбрасывает буфер вывода
static void prompt(const char *text){
    printf("%s", text);
    fflush(stdout);
}
//печатает
void print_menu(void){
    printf("\n=== Меню ===\n");
    printf("1  - поиск по id\n");
    printf("2  - поиск по фамилии\n");
    printf("3  - поиск по имени\n");
    printf("4  - поиск по группе\n");
    printf("5  - сортировка по id\n");
    printf("6  - сортировка по фамилии\n");
    printf("7  - сортировка по имени\n");
    printf("8  - сортировка по группе\n");
    printf("9  - показать всех студентов\n");
    printf("10 - в трассировочный файл: данные студента по id\n");
    printf("11 - в трассировочный файл: студенты с баллом выше среднего\n");
    printf("0  - выход\n");
    prompt("Ваш выбор: ");
}

//спрашивает, что искать, ищет и печатает результат
Status menu_find(const Student *array, size_t count, int choice){
    size_t *indices = NULL;
    size_t found = 0;
    Status status = STATUS_OK;
    if(choice == MENU_FIND_ID){
        size_t id = 0;
        prompt("Введите id: ");
        status = read_id(&id);
        if(status == STATUS_OK){
            status = find_by_id(array, count, id, &indices, &found);
        }
    }
    else{
        char key[MAX_INPUT];
        StringField field = FIELD_GROUP;
        const char *text = "Введите группу: ";
        if(choice == MENU_FIND_SECOND_NAME){
            field = FIELD_SECOND_NAME;
            text = "Введите фамилию: ";
        }
        else if(choice == MENU_FIND_NAME){
            field = FIELD_NAME;
            text = "Введите имя: ";
        }
        prompt(text);
        status = read_word(key, sizeof(key), field != FIELD_GROUP);
        if(status == STATUS_OK){
            status = find_by_string(array, count, field, key, &indices, &found);
        }
    }
    if(status == STATUS_OK){
        if(found == 0){
            printf("Студенты не найдены\n");
        }
        else{
            status = print_found(stdout, array, indices, found);
        }
    }
    free(indices);
    return status;
}
//сортирует массив по выбранному полю
Status menu_sort(Student *array, size_t count, int choice){
    Status status = STATUS_OK;
    switch(choice){
        case MENU_SORT_ID:
            status = sort_students(array, count, compare_by_id);
            break;
        case MENU_SORT_SECOND_NAME:
            status = sort_students(array, count, compare_by_second_name);
            break;
        case MENU_SORT_NAME:
            status = sort_students(array, count, compare_by_name);
            break;
        case MENU_SORT_GROUP:
            status = sort_students(array, count, compare_by_group);
            break;
        default:
            status = STATUS_ERROR_VALUE;
            break;
    }
    if(status == STATUS_OK){
        printf("Отсортировано\n");
    }
    return status;
}
//спрашивает id и записывает в трассировочный файл данные студента - ыио, группа, ср балл
Status menu_trace_id(const Student *array, size_t count, FILE *trace){
    size_t id = 0;
    size_t *indices = NULL;
    size_t found = 0;
    prompt("Введите id: ");
    Status status = read_id(&id);
    if(status == STATUS_OK){
        status = find_by_id(array, count, id, &indices, &found);
    }
    for(size_t i = 0; i < found && status == STATUS_OK; i++){
        double average = 0.0;
        status = student_average(&array[indices[i]], &average);
        if(status == STATUS_OK){
            status = write_student_info(trace, &array[indices[i]], average);
        }
    }
    if(status == STATUS_OK){
        if(found == 0){
            printf("Студент не найден, в файл ничего не записано\n");
        }
        else if(fflush(trace) != 0){
            status = STATUS_ERROR_FILE;
        }
        else{
            printf("Записано в трассировочный файл\n");
        }
    }
    free(indices);
    return status;
}

//записывает в трассировочный файл студентов с баллом выше среднего
Status menu_trace_above(const Student *array, size_t count, FILE *trace, double epsilon){
    size_t *indices = NULL;
    size_t found = 0;
    Status status = find_above_average(array, count, epsilon, &indices, &found);
    if(status == STATUS_OK){
        status = write_above_average(trace, array, indices, found);
    }
    if(status == STATUS_OK){
        if(fflush(trace) != 0){
            status = STATUS_ERROR_FILE;
        }
        else{
            printf("Записано в трассировочный файл\n");
        }
    }
    free(indices);
    return status;
}
//проверка файлов на идентичность
Status check_same_file(const char *file1, const char *file2, int *check) {
    if (file1 == NULL || file2 == NULL || check == NULL) {
        return STATUS_ERROR_NULL;
    }

    int fd1 = open(file1, O_RDONLY);
    if (fd1 < 0) {
        return STATUS_ERROR_FILE;
    }

    int fd2 = open(file2, O_RDONLY);
    if (fd2 < 0) {
        close(fd1);
        *check = 0;                 // второго файла ещё нет, значит это не тот же файл
        return STATUS_OK;
    }

    struct stat st1;
    struct stat st2;
    if (fstat(fd1, &st1) != 0 || fstat(fd2, &st2) != 0) {
        close(fd1);
        close(fd2);
        return STATUS_ERROR_FILE;
    }
    if (st1.st_dev == st2.st_dev && st1.st_ino == st2.st_ino) {
        *check = 1;
    } else {
        *check = 0;
    }
    close(fd1);
    close(fd2);
    return STATUS_OK;
}

int main(int argc, char **argv){
    if(argc != 3){
        fprintf(stderr, "Ошибка: нужно ровно 2 аргумента: <входной файл> <трассировочный файл>\n");
        return 1;
    }
    if(strcmp(argv[1], argv[2]) == 0){
        fprintf(stderr, "Ошибка: входной и трассировочный файлы должны различаться\n");
        return 1;
    }
    int same_file = 0;
    Status check_status = check_same_file(argv[1], argv[2], &same_file);
    if (check_status != STATUS_OK) {
        fprintf(stderr, "Ошибка проверки файлов: %s\n", status_message(check_status));
        return 1;
    }
    if (same_file) {
        fprintf(stderr, "Ошибка: входной и трассировочный файлы указывают на один файл\n");
        return 1;
    }
    Student *students = NULL;
    size_t count = 0;
    Status status = read_student(argv[1], &students, &count);
    if(status != STATUS_OK){
        fprintf(stderr, "Ошибка чтения файла: %s\n", status_message(status));
        return 1;
    }
    FILE *trace = fopen(argv[2], "w");
    if(trace == NULL){
        fprintf(stderr, "Ошибка: не удалось открыть трассировочный файл\n");
        free_students(students, count);
        return 1;
    }
    const double epsilon = 1e-9;
    int result = 0;
    int running = 1;
    while(running){
        print_menu();
        int choice = 0;
        status = read_menu_choice(&choice);
        if(status == STATUS_OK){
            switch(choice){
                case MENU_EXIT:
                    running = 0;
                    break;
                case MENU_FIND_ID:
                case MENU_FIND_SECOND_NAME:
                case MENU_FIND_NAME:
                case MENU_FIND_GROUP:
                    status = menu_find(students, count, choice);
                    break;
                case MENU_SORT_ID:
                case MENU_SORT_SECOND_NAME:
                case MENU_SORT_NAME:
                case MENU_SORT_GROUP:
                    status = menu_sort(students, count, choice);
                    break;
                case MENU_PRINT_ALL:
                    status = print_students(stdout, students, count);
                    break;
                case MENU_TRACE_ID:
                    status = menu_trace_id(students, count, trace);
                    break;
                case MENU_TRACE_ABOVE:
                    status = menu_trace_above(students, count, trace, epsilon);
                    break;
                default:
                    status = STATUS_ERROR_VALUE;
                    break;
            }
        }
        if(feof(stdin)){
            running = 0;
        }
        else if(status != STATUS_OK){
            printf("Ошибка: %s\n", status_message(status));
        }
    }
    if(fclose(trace) != 0){
        fprintf(stderr, "Ошибка закрытия трассировочного файла\n");
        result = 1;
    }
    free_students(students, count);
    return result;
}