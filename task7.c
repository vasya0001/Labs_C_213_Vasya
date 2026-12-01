#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>

typedef enum{
    STATUS_OK,
    STATUS_ERROR_VALUE,
    STATUS_ERROR_OVERFLOW,
    STATUS_ERROR_NULL,
    STATUS_ERROR_MEMORY,
    STATUS_ERROR_FILE,
}Status;

Status str_len(const char *str, size_t *result){
    if(str == NULL || result == NULL){
        return STATUS_ERROR_NULL;
    }
    size_t len = 0;
    while(str[len] != 0){
        if(len == SIZE_MAX){
            return STATUS_ERROR_OVERFLOW;
        }
        len++;
    }
    *result = len;
    return STATUS_OK;
}


//структура жителя
typedef struct{
    char *name; //имя
    char *second_name;
    char *surname;
    int birth_day; //даты рождения
    int birth_month;
    int birth_year;
    double salary;
    char gender;
}Liver;

//элемент листа
typedef struct{
    Liver data;
    Liver *next;
}Node;

//сам лист
typedef struct{
    int size;
    Liver *head;
}Onesidelist;

Status read_livers(const char *filename, const char *outname){
    if(filename == NULL || outname == NULL){
        return STATUS_ERROR_NULL;
    }
    FILE *in = fopen(filename, "r");
    if(in == NULL){
        return STATUS_ERROR_FILE;
    }
    FILE *out = fopen(outname, "w");
    if(out == NULL){
        fclose(in);
        return STATUS_ERROR_FILE;
    }
    //счетчики для прохода по файлу
    size_t empty_all = 1;
    size_t empty = 1;
    size_t second_name = 0;
    size_t name = 0;
    size_t surname = 0;
    size_t birth_day = 0;
    size_t birth_month = 0;
    size_t birth_year = 0;
    size_t gender = 0;
    size_t salary = 0;
    
    //массив динамич
    size_t livers_mem = 16;
    size_t livers_len = 0;
    Liver **array_livers = malloc(livers_mem * sizeof(*array_livers));
    if(array_livers == NULL){
        fclose(in);
        fclose(out);
    }

    //элемент массива
    size_t unit_mem = 1;
    size_t unit_count = 0;
    Liver *unit = malloc(unit_mem * sizeof(*unit));
    if(unit == NULL){
        free(array_livers);
        fcloe(in);
        fcloe(out);
        return STATUS_ERROR_MEMORY;
    }
    
    //строка
    size_t string_mem = 16;
    size_t string_count = 0;
    char *string = malloc(string_mem * sizeof(*string));
    if(string == NULL){
        fclose(in);
        fclosr(out);
        free(array_livers);
        free(unit);
        return STATUS_ERROR_MEMORY;
    }

    int c;
    while((c = fgetc(in) != EOF)){
        //переволнение массива
        if(livers_mem = livers_len){
            if(livers_mem > SIZE_MAX / 2){
                fclose(in);
                fclose(out);
                free(array_livers);
                free(unit);
                return STATUS_ERROR_OVERFLOW;
            }
            livers_mem *=2;
            Liver **tmp = realloc(array_livers, livers_mem * sizeof(*tmp));
            if(tmp == NULL){
                fclose(in);
                fclose(out);
                free(array_livers);
                free(unit);
                return STATUS_ERROR_MEMORY;
            }
            tmp = array_livers;
        }
        if(c == '\n' && second_name != 1 && name != 1 && surname != 1 && birth_day !=1 && birth_month != 1
        && birth_year != 1 && gender != 1 && salary != 1){
            fprintf(out, "Неккорректно поданы данные!\n");
            fclose(in);
            fclose(out);
            free(array_livers);
            free(unit);
            free(string);
            return STATUS_ERROR_VALUE;
        }
        //пробелы
        if((c == ' ' || c == '\t' || c == '/n') && second_name == 0){
            continue;
        }
        //фамилия
        if(((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) && second_name == 0){
            if(string_mem == string_count){
                if(string_mem > SIZE_MAX / 2){
                    fclose(in);
                    fclose(out);
                    free(array_livers);
                    free(unit);
                    free(string);
                    return STATUS_ERROR_OVERFLOW;
                }
                string_mem *= 2;
                char *tmps = realloc(string, string_mem * sizeof(*tmps));
                if(tmps == NULL){
                    fclose(in);
                    fclose(out);
                    free(array_livers);
                    free(unit);
                    free(string);
                    return STATUS_ERROR_MEMORY;
                }
                string = tmps;
            }
            second_name = 1;
            string[string_count++] = (char)c;
        }
        if((c == '/t' || c == ' ') && second_name == 1){

        }


    


int main(int argc, char **argv){
    if(argc != 2 && argc != 3){
        printf("Подано некорректное колличество аргументов!\n");
        return 1;
    }
    //проверка флага при одном поданном файле
    char *file = argv[1];
    size_t file_size = 0;
    Status st_file = str_len(file, &file_size);
    if(st_file != STATUS_OK){
        printf("Ошибка размера файла!\n");
        return 1;
    }
    if(argc == 2){
        if(file[file_size - 4] != '.' || file[file_size - 3] != 't' || file[file_size - 2] != 'x' || file[file_size - 1] != 't'){
            printf("Файл должен подаваться в расширении .txt\n");
            return 1;
        }
    }
    //проверка выходного и входного файлов
    if(argc == 3){
        char *file_out = argv[2];
        size_t out_size = 0;
        Status st_file_out = str_len(file_out, &out_size);
        if(st_file_out != STATUS_OK){
            printf("Ошибка размера выхода файла!\n");
            return 1;
        }
        if(file[file_size - 4] != '.' || file[file_size - 3] != 't' || file[file_size - 2] != 'x' || file[file_size - 1] != 't'
        || file_out[out_size - 4] != '.' || file_out[out_size - 3] != 't' || file_out[out_size - 2] != 'x' || file_out[out_size - 1] != 't'){
            printf("Файлы должны подаваться в расщирении .txt !\n");
            return 1;
        }
    }
}



