#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include <float.h>
#include <string.h>
#include <stdlib.h>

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

// 1 - дата существует, 0 - нет
static int valid_date(int d, int m, int y){
    if(y < 1909 || y > 2026 || m < 1 || m > 12 || d < 1){
        return 0;
    }
    int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    int max = days[m - 1];
    if(m == 2 && leap){
        max = 29;
    }
    return d <= max;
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

Status read_livers(const char *filename, const char *outname, Liver ***result, size_t *count){
    if(filename == NULL || outname == NULL || result == NULL || count == NULL){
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
    size_t empty = 1;
    size_t second_name = 0;
    size_t name = 0;
    size_t surname = 0;
    size_t birth_day = 0;
    size_t birth_month = 0;
    size_t birth_year = 0;
    size_t gender = 0;
    size_t salary = 0;
    size_t dot = 0;
    
    //массив динамич
    size_t livers_mem = 16;
    size_t livers_len = 0;
    Liver **array_livers = malloc(livers_mem * sizeof(*array_livers));
    if(array_livers == NULL){
        fclose(in);
        fclose(out);
        return STATUS_ERROR_MEMORY;
    }

    //элемент массива
    size_t unit_mem = 1;
    size_t unit_count = 0;
    Liver *unit = calloc(unit_mem, sizeof(*unit));
    if(unit == NULL){
        free(array_livers);
        fclose(in);
        fclose(out); 
        return STATUS_ERROR_MEMORY;
    }
    
    //строка
    size_t string_mem = 16;
    size_t string_count = 0;
    char *string = malloc(string_mem * sizeof(*string));
    if(string == NULL){
        fclose(in);
        fclose(out);
        free(array_livers);
        free(unit);
        return STATUS_ERROR_MEMORY;
    }

    int c;
    int eof_sent = 0;
    while(1){
        c = fgetc(in);
        if(c == EOF){
            if(eof_sent){ break; }
            eof_sent = 1;
            c = '\n';                // в конце файла считаем, что строка завершилась
        }
        //переволнение массива
        if(livers_mem == livers_len){
            if(livers_mem > SIZE_MAX / 2){
                fclose(in);
                fclose(out);
                free(array_livers);
                free(unit);
                free(string); 
                return STATUS_ERROR_OVERFLOW;
            }
            livers_mem *=2;
            Liver **tmp = realloc(array_livers, livers_mem * sizeof(*tmp));
            if(tmp == NULL){
                fclose(in);
                fclose(out);
                free(array_livers);
                free(unit);
                free(string);
                return STATUS_ERROR_MEMORY;
            }
            array_livers = tmp;
        }
        //переволнение строки
        if(string_count + 1 == string_mem){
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
        if(c == '\n' && second_name != 0 && name != 2 && surname != 2 && birth_day !=2 && birth_month != 2
        && birth_year != 2 && gender != 2 && salary != 2){
            fprintf(out, "Неккорректно поданы данные!\n");
            fclose(in);
            fclose(out);
            free(array_livers);
            free(unit);
            free(string);
            return STATUS_ERROR_VALUE;
        }
        //пробелы перед фамилией
        if ((c == ' ' || c == '\t' || c == '\n') && second_name == 0 && empty == 1) {
            continue;
        }

        //наступ на фамилию
        if (((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) && second_name == 0) {
            empty = 0;
            second_name = 1;
            string[string_count++] = (char)c;
            continue;
        }

        //далее
        if (((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) && second_name == 1 && empty == 0) {
            string[string_count++] = (char)c;
            continue;
        }

        //сохраняем фамилию
        if ((c == ' ' || c == '\t' || c == '\n') && second_name == 1 && empty == 0) {
            char *word_sec_name = malloc((string_count + 1) * sizeof(*word_sec_name));
            if (word_sec_name == NULL) {
                fclose(in);
                fclose(out);
                free(array_livers);
                free(unit);
                free(string);
                return STATUS_ERROR_MEMORY;
            }
            for (size_t i = 0; i < string_count; i++) {
                word_sec_name[i] = string[i];
            }
            word_sec_name[string_count] = '\0';

            unit->second_name = word_sec_name;
            string_count = 0;
            string[0] = '\0';
            empty = 1;
            second_name = 2; 
        }

        //пробелы перед именем
        if((c == '\t' || c == ' ') && empty == 1 && second_name == 2 && name == 0){
            continue;
        }
        //наступили на имя
        if(((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) && empty == 1 && second_name == 2 && name == 0){
            empty = 0;
            name = 1;
            string[string_count++] = (char)c;
            continue;
        }
        //идем по имени
        if(((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) && empty == 0 && name == 1){
            string[string_count++] = (char)c;
            continue;
        }
        //имя закончилось, записываем
        if((c == '\t' || c == ' ') && empty == 0 && name == 1){
            empty = 1;
            char *word_name = malloc((string_count + 1) * sizeof(*word_name));
            if(word_name == NULL){
                fclose(in);
                fclose(out);
                free(string);
                free(array_livers);
                free(unit);
                return STATUS_ERROR_MEMORY;
            }
            for(size_t i = 0;i<string_count;i++){
                word_name[i] = string[i];
            }
            word_name[string_count] = '\0'; 
            unit->name = word_name;
            string_count = 0;
            name = 2;
        }
        //перед отчеством или возрастом
        if((c == '\t' || c == ' ') && name == 2 && empty == 1){
            continue;
        }
        //если попалась отчество находим ее и обрабатываем
        if(((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) && name == 2 && empty == 1 && surname == 0){
            surname = 1;
            empty = 0;
            string[string_count++] = (char)c;
            continue;
        }
        //идем
        if(((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) && surname == 1 && empty == 0){
            string[string_count++] = (char)c;
            continue;
        }
        //дошли до конца
        if((c == '\t' || c == ' ') && surname == 1 && empty == 0){
            empty = 1;
            char *surname_word = malloc((string_count + 1) * sizeof(*surname_word));
            if(surname_word == NULL){
                fclose(in);
                fclose(out);
                free(array_livers);
                free(unit);
                free(string);
                return STATUS_ERROR_MEMORY;
            }
            for(size_t i = 0;i<string_count;i++){
                surname_word[i] = string[i];
            }
            surname_word[string_count] = '\0';
            unit -> surname = surname_word;
            surname = 2;
            string_count = 0;
        }
        // если отчества не было или уже прочитано
        if ((c >= '0' && c <= '9') && empty == 1 && name == 2 && (surname == 0 || surname == 2) && birth_day == 0) {
            if (surname == 0) {
                char *surname_empty_word = malloc(sizeof(*surname_empty_word));
                if (surname_empty_word == NULL) {
                    fclose(in);
                    fclose(out);
                    free(array_livers);
                    free(unit);
                    free(string);
                    return STATUS_ERROR_MEMORY;
                }
                surname_empty_word[0] = '\0';
                unit->surname = surname_empty_word;
                surname = 2;
            }
            birth_day = 1;
            empty = 0;
            string[string_count++] = (char)c;
            continue;
        }
        //идем по числу
        if((c >= '0' && c <= '9') && empty == 0 && birth_day == 1){
            string[string_count++] = (char)c;
            continue;
        }
        //выход из числа и проверка на нормальность
        if((c == ',') && empty == 0 && birth_day == 1){
            empty = 1;
            int result = 0;
            for(size_t i = 0; i< string_count;i++){
                int digit = (string[i] - '0');
                //переволнение 
                if (result > (INT_MAX - digit) / 10) {
                    fclose(in);
                    fclose(out);
                    free(array_livers);
                    free(unit);
                    free(string);
                    return STATUS_ERROR_OVERFLOW;
                }
                result = result * 10 + digit;
            }
            if(result < 1 || result > 31){
                fclose(in);
                fclose(out);
                free(array_livers);
                free(unit);
                free(string);
                return STATUS_ERROR_OVERFLOW;
            }
            unit -> birth_day = result;
            string_count = 0;
            birth_day = 2;
            continue;
        }
        //перед месяцем
        if((c == '\t' || c == ' ') && birth_day == 2 && empty == 1){
            continue;
        }
        //чтение месяца
        if((c >= '0' && c <= '9')&& empty == 1 && birth_day == 2 && birth_month == 0){
            empty = 0;
            string[string_count++] = (char)c;
            birth_month = 1;
            continue;
        }
        //запись числа месяца
        if((c >= '0' && c <= '9') && empty == 0 && birth_month == 1 && birth_day == 2){
            string[string_count++] = (char)c;
            continue;
        }
        //конец месяца, запись
        if(c == ',' && empty == 0 && birth_month == 1 && birth_day == 2){
            empty = 1;
            int month_result = 0;
            for(size_t i = 0; i< string_count;i++){
                int month_digit = string[i] - '0';
                 //переволнение 
                if (month_result > (INT_MAX - month_digit) / 10) {
                    fclose(in);
                    fclose(out);
                    free(array_livers);
                    free(unit);
                    free(string);
                    return STATUS_ERROR_OVERFLOW;
                }
                month_result = month_result * 10 + month_digit;
            }
            if(month_result < 1 || month_result > 12){
                fprintf(out, "Неверно подан месяц!");
                fclose(in);
                fclose(out);
                free(array_livers);
                free(unit);
                free(string);
                return STATUS_ERROR_VALUE;
            }
            unit ->birth_month = month_result;
            birth_month = 2;
            string_count = 0;
            continue;
        }
        //перед год
        if((c == '\t' || c == ' ') && birth_month == 2 && empty == 1 && birth_year == 0){
            continue;
        }
        //выявлен год
        if((c >= '0'&& c <= '9') && empty == 1 && birth_month == 2 && birth_year == 0){
            empty = 0;
            string[string_count++] = (char)c;
            birth_year = 1;
            continue;
        }
        //идем по году
        if((c >= '0' && c <= '9') && empty == 0 && birth_month == 2 && birth_year == 1){
            string[string_count++] = (char)c;
            continue;
        }
        //вышли из года
        if((c == '\t' || c == ' ') && empty == 0 && birth_year == 1){
            empty = 1;
            int year_result = 0;
            for(size_t i = 0;i<string_count;i++){
                int year_digit = string[i] - '0';
                if (year_result > (INT_MAX - year_digit) / 10) {
                    fclose(in);
                    fclose(out);
                    free(array_livers);
                    free(unit);
                    free(string);
                    return STATUS_ERROR_OVERFLOW;
                }
                year_result = year_result * 10 + year_digit;
            }
            if(year_result > 2026 || year_result < 1909){
                fprintf(out,"Неправильно введен год пользователя!"); 
                fclose(in);
                fclose(out);
                free(array_livers);
                free(unit);
                free(string);
                return STATUS_ERROR_VALUE;
            }
            if(!valid_date(unit->birth_day, unit->birth_month, year_result)){
                fprintf(out, "Такой даты не существует!\n");
                fclose(in);
                fclose(out);
                free(array_livers);
                free(unit);
                free(string);
                return STATUS_ERROR_VALUE;
            }
            birth_year = 2;
            string_count = 0;
            unit ->birth_year = year_result;
            continue;
        }
        //перед гендером
        if((c == '\t' || c == ' ') && birth_year == 2 && empty == 1){
            continue;
        }
        //нашли гендер
        if((c == 'W' || c == 'M') && empty == 1 && birth_year == 2 && gender == 0){
            empty = 1;
            unit->gender = (char)c;
            gender = 2;
            string_count = 0;
            continue;
        }
        //перед зп
        if((c == '\t' || c == ' ') && gender == 2 && empty == 1){
            continue;
        }
        //нашли зп
        if((c >= '0' && c <= '9') && empty == 1 && gender == 2 && salary == 0){
            empty = 0;
            salary = 1;
            string[string_count++] = (char)c;
            continue;
        }
        //нашли точку
        if (c == '.' && empty == 0 && salary == 1 && gender == 2) {
            dot += 1;
            if (dot > 1) {
                fclose(in);
                fclose(out);
                free(array_livers);
                free(unit);
                free(string);
                return STATUS_ERROR_VALUE;
            }
            string[string_count++] = (char)c;
            continue;
        }
        //нашли цифры
        if((c >= '0' && c <= '9') && empty == 0 && salary == 1 && (dot == 1 || dot == 0)){
            string[string_count++] = (char)c;
            continue;
        }
        //дошли до конца зп
        if((c == '\t' || c == ' ' || c == '\n') && empty == 0 && salary == 1){
            double res = 0;
            double res_scale = 0;
            double scale = 0.1;
            dot = 0;
            for(size_t i = 0;i <string_count;i++){
                if(string[i] == '.'){
                    dot = 1;
                    continue;
                }
                double digit = (double)(string[i] - '0');
                if (dot == 0) {
                    if (res > (DBL_MAX - digit) / 10.0) {
                        fclose(in);
                        fclose(out);
                        free(array_livers);
                        free(unit);
                        free(string);
                        return STATUS_ERROR_OVERFLOW;
                    }
                    res = res * 10.0 + digit;
                } else {
                    if (res_scale > DBL_MAX - digit * scale) {
                        fclose(in);
                        fclose(out);
                        free(array_livers);
                        free(unit);
                        free(string);
                        return STATUS_ERROR_OVERFLOW;
                    }
                    res_scale += digit * scale;
                    scale *= 0.1;
                }
            }
            dot = 0;
            empty = 1;
            unit -> salary = res + res_scale;
            salary = 2;
            string_count = 0;
        }

        // запись жителя: и когда '\n' сразу после цифр, и когда перед ним пробелы
        if (c == '\n' && salary == 2) {
            array_livers[livers_len++] = unit;
            unit = calloc(1, sizeof(*unit));
            if (unit == NULL) {
                fclose(out);
                fclose(in);
                free(string);
                free(array_livers);
                return STATUS_ERROR_MEMORY;
            }
            empty = 1;
            second_name = 0;
            name = 0;
            surname = 0;
            birth_day = 0;
            birth_month = 0;
            birth_year = 0;
            gender = 0;
            salary = 0;
            dot = 0;
            string_count = 0;
            string[0] = '\0';
        }
    }

    // Проверка состояния при EOF
    int valid_eof = (empty == 1 &&
                     (second_name == 0 || second_name == 2) &&
                     (name == 0 || name == 2) &&
                     (surname == 0 || surname == 2) &&
                     (birth_day == 0 || birth_day == 2) &&
                     (birth_month == 0 || birth_month == 2) &&
                     (birth_year == 0 || birth_year == 2) &&
                     (gender == 0 || gender == 2) &&
                     (salary == 0 || salary == 2));

    if (valid_eof && salary == 2) {
        //проверка переполнения при окончании
        if (livers_len == livers_mem) {
            if (livers_mem > SIZE_MAX / 2) {
                fclose(in);
                fclose(out);
                free(string);
                free(unit);
                free(array_livers);
                return STATUS_ERROR_OVERFLOW;
            }
            livers_mem *= 2;
            Liver **tmp = realloc(array_livers, livers_mem * sizeof(*tmp));
            if (tmp == NULL) {
                fclose(in);
                fclose(out);
                free(string);
                free(unit);
                free(array_livers);
                return STATUS_ERROR_MEMORY;
            }
            array_livers = tmp;
        }
        array_livers[livers_len++] = unit;
        unit = NULL;
    }

    free(unit);
    free(string);
    fclose(in);
    fclose(out);
    *result = array_livers;
    *count = livers_len;
    return STATUS_OK;
}

//узел листа
typedef struct Node{
    Liver *data;
    struct Node *next;
}Node;

static Status create_node(Liver *data, Node **out_node){
    if(data == NULL || out_node == NULL){
        return STATUS_ERROR_NULL;
    }
    Node *node = malloc(sizeof(*node));
    if(node == NULL){
        return STATUS_ERROR_MEMORY;
    }
    node -> data = data;
    node -> next = NULL;
    *out_node = node;
    return STATUS_OK;
}

static int compare_age_asc(const Liver *a, const Liver *b) {
    if (a->birth_year > b->birth_year) {
        return -1;
    }
    if (a->birth_year < b->birth_year) {
        return 1;
    }

    if (a->birth_month > b->birth_month) {
        return -1;
    }
    if (a->birth_month < b->birth_month) {
        return 1;
    }

    if (a->birth_day > b->birth_day) {
        return -1;
    }
    if (a->birth_day < b->birth_day) {
        return 1;
    }
    return 0;
}

Status insertion_sort_by_age(Liver **array_livers, size_t len) {
    if (array_livers == NULL && len > 0) {
        return STATUS_ERROR_NULL;
    }
    if (len < 2) {
        return STATUS_OK;
    }

    for (size_t i = 1; i < len; i++) {
        if (array_livers[i] == NULL) {
            return STATUS_ERROR_NULL;
        }
        Liver *key = array_livers[i];
        size_t j = i;

        while (j > 0) {
            if (array_livers[j - 1] == NULL) {
                return STATUS_ERROR_NULL;
            }
            if (compare_age_asc(array_livers[j - 1], key) <= 0) {
                break;
            }
            array_livers[j] = array_livers[j - 1];
            j--;
        }
        array_livers[j] = key;
    }

    return STATUS_OK;
}
//функция переноса массива в односвязный список
Status array_to_list(Liver **array_livers, size_t len, Node **out_head) {
    if (out_head == NULL) {
        return STATUS_ERROR_NULL;
    }
    if (array_livers == NULL && len > 0) {
        return STATUS_ERROR_NULL;
    }
    Node *head = NULL;
    Node *tail = NULL;
    for (size_t i = 0; i < len; i++) {
        if (array_livers[i] == NULL) {
            // При ошибке освобождаем уже созданные узлы списка
            while (head != NULL) {
                Node *tmp = head->next;
                free(head);
                head = tmp;
            }
            return STATUS_ERROR_NULL;
        }
        Node *node = malloc(sizeof(*node));
        if (node == NULL) {
            while (head != NULL) {
                Node *tmp = head->next;
                free(head);
                head = tmp;
            }
            return STATUS_ERROR_MEMORY;
        }
        node->data = array_livers[i];
        node->next = NULL;
        if (head == NULL) {
            head = node;
            tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
    }
    *out_head = head;
    return STATUS_OK;
}

//парсинг int
static int parse_int_strict(const char *str, int *out_val) {
    if (str == NULL || out_val == NULL || str[0] == '\0') {
        return 0;
    }

    int val = 0;
    for (size_t i = 0; str[i] != '\0'; i++) {
        if (str[i] < '0' || str[i] > '9') {
            return 0;
        }
        int digit = str[i] - '0';
        if (val > (INT_MAX - digit) / 10) {
            return 0;
        }
        val = val * 10 + digit;
    }

    *out_val = val;
    return 1;
}

//парсинг double
static int parse_double_strict(const char *str, double *out_val) {
    if (str == NULL || out_val == NULL || str[0] == '\0') {
        return 0;
    }

    int seen_dot = 0;
    int seen_digit = 0;
    double res = 0.0;
    double res_scale = 0.0;
    double scale = 0.1;

    for (size_t i = 0; str[i] != '\0'; i++) {
        char ch = str[i];
        if (ch == '.') {
            if (seen_dot) {
                return 0;
            }
            seen_dot = 1;
            continue;
        }
        if (ch < '0' || ch > '9') {
            return 0;
        }

        seen_digit = 1;
        double digit = (double)(ch - '0');
        if (!seen_dot) {
            if (res > (DBL_MAX - digit) / 10.0) {
                return 0;
            }
            res = res * 10.0 + digit;
        } else {
            if (res_scale > DBL_MAX - digit * scale) {
                return 0;
            }
            res_scale += digit * scale;
            scale *= 0.1;
        }
    }

    if (!seen_digit) {
        return 0;
    }

    double total = res + res_scale;
    if (total > DBL_MAX) {
        return 0;
    }

    *out_val = total;
    return 1;
}

//сравнение с полем
static int liver_matches_param(const Liver *liver, const char *par, const char *str) {
    if (liver == NULL || par == NULL || str == NULL) {
        return 0;
    }

    if (strcmp(par, "name") == 0) {
        return liver->name != NULL && strcmp(liver->name, str) == 0;
    }
    if (strcmp(par, "second_name") == 0) {
        return liver->second_name != NULL && strcmp(liver->second_name, str) == 0;
    }
    if (strcmp(par, "surname") == 0) {
        return liver->surname != NULL && strcmp(liver->surname, str) == 0;
    }
    if (strcmp(par, "gender") == 0) {
        return str[0] != '\0' && str[1] == '\0' && liver->gender == str[0];
    }
    if (strcmp(par, "birth_day") == 0) {
        int val = 0;
        if (!parse_int_strict(str, &val)) {
            return 0;
        }
        return liver->birth_day == val;
    }
    if (strcmp(par, "birth_month") == 0) {
        int val = 0;
        if (!parse_int_strict(str, &val)) {
            return 0;
        }
        return liver->birth_month == val;
    }
    if (strcmp(par, "birth_year") == 0) {
        int val = 0;
        if (!parse_int_strict(str, &val)) {
            return 0;
        }
        return liver->birth_year == val;
    }
    if (strcmp(par, "salary") == 0) {
        double val = 0.0;
        if (!parse_double_strict(str, &val)) {
            return 0;
        }
        double diff = liver->salary - val;
        if (diff < 0.0) {
            diff = -diff;
        }
        return diff < 1e-9;
    }

    return -1;
}

//вывод полностью жителя
static void print_liver_full(FILE *out, const Liver *liver) {
    const char *sec = (liver->second_name != NULL) ? liver->second_name : "";
    const char *nm = (liver->name != NULL) ? liver->name : "";
    const char *sur = (liver->surname != NULL) ? liver->surname : "";

    fprintf(out, "%s %s %s %d,%d,%d %c %.2f\n",
            sec,
            nm,
            sur,
            liver->birth_day,
            liver->birth_month,
            liver->birth_year,
            liver->gender,
            liver->salary);
}
//копировние
static Status copy_str_field(const char *src, char **out_dst) {
    if (src == NULL || out_dst == NULL) {
        return STATUS_ERROR_NULL;
    }
    size_t len = strlen(src);
    char *copy = malloc((len + 1) * sizeof(*copy));
    if (copy == NULL) {
        return STATUS_ERROR_MEMORY;
    }
    memcpy(copy, src, len + 1);
    *out_dst = copy;
    return STATUS_OK;
}

//проверка поля
static Status apply_one_field(Liver *liver, const char *par, const char *new_val) {
    if (liver == NULL || par == NULL || new_val == NULL) {
        return STATUS_ERROR_NULL;
    }

    if (strcmp(par, "name") == 0) {
        char *copy = NULL;
        Status st = copy_str_field(new_val, &copy);
        if (st != STATUS_OK) {
            return st;
        }
        free(liver->name);
        liver->name = copy;
        return STATUS_OK;
    }
    if (strcmp(par, "second_name") == 0) {
        char *copy = NULL;
        Status st = copy_str_field(new_val, &copy);
        if (st != STATUS_OK) {
            return st;
        }
        free(liver->second_name);
        liver->second_name = copy;
        return STATUS_OK;
    }
    if (strcmp(par, "surname") == 0) {
        char *copy = NULL;
        Status st = copy_str_field(new_val, &copy);
        if (st != STATUS_OK) {
            return st;
        }
        free(liver->surname);
        liver->surname = copy;
        return STATUS_OK;
    }
    if (strcmp(par, "gender") == 0) {
        if ((new_val[0] != 'M' && new_val[0] != 'W') || new_val[1] != '\0') {
            return STATUS_ERROR_VALUE;
        }
        liver->gender = new_val[0];
        return STATUS_OK;
    }
    if (strcmp(par, "birth_day") == 0) {
        int val = 0;
        if (!parse_int_strict(new_val, &val) || val < 1 || val > 31) {
            return STATUS_ERROR_VALUE;
        }
        liver->birth_day = val;
        return STATUS_OK;
    }
    if (strcmp(par, "birth_month") == 0) {
        int val = 0;
        if (!parse_int_strict(new_val, &val) || val < 1 || val > 12) {
            return STATUS_ERROR_VALUE;
        }
        liver->birth_month = val;
        return STATUS_OK;
    }
    if (strcmp(par, "birth_year") == 0) {
        int val = 0;
        if (!parse_int_strict(new_val, &val) || val < 1909 || val > 2026) {
            return STATUS_ERROR_VALUE;
        }
        liver->birth_year = val;
        return STATUS_OK;
    }
    if (strcmp(par, "salary") == 0) {
        double val = 0.0;
        if (!parse_double_strict(new_val, &val) || val < 0.0) {
            return STATUS_ERROR_VALUE;
        }
        liver->salary = val;
        return STATUS_OK;
    }

    return STATUS_ERROR_VALUE;
}

//изменить поле по номеру или сразу все
Status change_user_field(Node **head, const char *par, const char *new_val, size_t number) {
    if (head == NULL || par == NULL || new_val == NULL) {
        return STATUS_ERROR_NULL;
    }
    if (*head == NULL || (*head)->data == NULL) {
        return STATUS_ERROR_VALUE;
    }
    Liver probe = {NULL, NULL, NULL, 1, 1, 2000, 0.0, 'M'};
    Status precheck = apply_one_field(&probe, par, new_val);
    free(probe.name);
    free(probe.second_name);
    free(probe.surname);
    if (precheck != STATUS_OK) {
        return precheck;
    }
    size_t idx = 1;
    Node *curr = *head;

    if (number == 0) {
        while (curr != NULL) {
            if (curr->data == NULL) {
                return STATUS_ERROR_NULL;
            }
            Status st = apply_one_field(curr->data, par, new_val);
            if (st != STATUS_OK) {
                return st;
            }
            curr = curr->next;
            idx++;
        }
        return STATUS_OK;
    }
    while (curr != NULL && idx < number) {
        curr = curr->next;
        idx++;
    }
    if (curr == NULL || curr->data == NULL) {
        return STATUS_ERROR_VALUE;
    }
    return apply_one_field(curr->data, par, new_val);
}

//финальная функция для вставки в файл
Status search_and_print(const char *par, const char *str, Node **head, const char *outname) {
    if (par == NULL || str == NULL || head == NULL || outname == NULL) {
        return STATUS_ERROR_NULL;
    }
    Liver dummy = {NULL, NULL, NULL, 0, 0, 0, 0.0, 'M'};
    if (liver_matches_param(&dummy, par, str) == -1) {
        return STATUS_ERROR_VALUE;
    }
    FILE *out = fopen(outname, "w");
    if (out == NULL) {
        return STATUS_ERROR_FILE;
    }

    Node *curr = *head;
    while (curr != NULL) {
        if (curr->data != NULL && liver_matches_param(curr->data, par, str) == 1) {
            print_liver_full(out, curr->data);
        }
        curr = curr->next;
    }
    fclose(out);
    return STATUS_OK;
}
/* ---------- Undo ---------- */

static void insert_sorted(Node **head, Node *node);
static void resort(Node **head);

typedef enum{ OP_ADD, OP_DELETE, OP_CHANGE }OpType;

typedef struct{
    Liver *target;   // изменённый житель
    Liver *old;      // его копия до изменения
}Saved;

typedef struct{
    OpType type;
    Liver *liver;        // OP_ADD: добавленный (в списке); OP_DELETE: удалённый (принадлежит истории)
    Saved *saved;        // OP_CHANGE: старые значения
    size_t saved_count;
}Op;

typedef struct{
    Op *ops;
    size_t count;    // сколько операций можно отменить
    size_t cap;
}History;

static void free_liver(Liver *l){
    if(l == NULL){ return; }
    free(l->name);
    free(l->second_name);
    free(l->surname);
    free(l);
}

static void free_list(Node *h){
    while(h != NULL){
        Node *next = h->next;
        free_liver(h->data);
        free(h);
        h = next;
    }
}

static Status copy_opt(const char *src, char **dst){
    if(src == NULL){
        *dst = NULL;
        return STATUS_OK;
    }
    return copy_str_field(src, dst);
}

static Status copy_liver(const Liver *src, Liver **out){
    Liver *l = calloc(1, sizeof(*l));
    if(l == NULL){ return STATUS_ERROR_MEMORY; }
    Status st = copy_opt(src->name, &l->name);
    if(st == STATUS_OK){ st = copy_opt(src->second_name, &l->second_name); }
    if(st == STATUS_OK){ st = copy_opt(src->surname, &l->surname); }
    if(st != STATUS_OK){
        free_liver(l);
        return st;
    }
    l->birth_day = src->birth_day;
    l->birth_month = src->birth_month;
    l->birth_year = src->birth_year;
    l->salary = src->salary;
    l->gender = src->gender;
    *out = l;
    return STATUS_OK;
}

// освобождает то, чем владеет запись истории
static void free_op(Op *op){
    if(op->type == OP_DELETE){
        free_liver(op->liver);
    }else if(op->type == OP_CHANGE){
        for(size_t i = 0; i < op->saved_count; i++){
            free_liver(op->saved[i].old);
        }
        free(op->saved);
    }
}

// место под запись резервируем ДО модификации
Status history_reserve(History *h){
    if(h == NULL){ return STATUS_ERROR_NULL; }
    if(h->count < h->cap){ return STATUS_OK; }
    if(h->cap > SIZE_MAX / 2 / sizeof(Op)){ return STATUS_ERROR_OVERFLOW; }
    size_t new_cap = (h->cap == 0) ? 8 : h->cap * 2;
    Op *tmp = realloc(h->ops, new_cap * sizeof(*tmp));
    if(tmp == NULL){ return STATUS_ERROR_MEMORY; }
    h->ops = tmp;
    h->cap = new_cap;
    return STATUS_OK;
}

// вызывать после успешной модификации (после history_reserve)
void history_push(History *h, Op op){
    h->ops[h->count++] = op;
}

void history_free(History *h){
    if(h == NULL){ return; }
    for(size_t i = 0; i < h->count; i++){
        free_op(&h->ops[i]);
    }
    free(h->ops);
    h->ops = NULL;
    h->count = 0;
    h->cap = 0;
}

// запоминаем старые значения жителей, которых затронет изменение 
static Status save_for_change(const Node *head, size_t number, Op *op){
    size_t total = 0;
    for(const Node *c = head; c != NULL; c = c->next){ total++; }
    if(number > total){ return STATUS_ERROR_VALUE; }
    size_t cnt = (number == 0) ? total : 1;

    op->type = OP_CHANGE;
    op->liver = NULL;
    op->saved = NULL;
    op->saved_count = 0;
    if(cnt == 0){ return STATUS_OK; }

    op->saved = calloc(cnt, sizeof(*op->saved));
    if(op->saved == NULL){ return STATUS_ERROR_MEMORY; }
    op->saved_count = cnt;

    const Node *c = head;
    for(size_t i = 1; i < number; i++){ c = c->next; }
    for(size_t i = 0; i < cnt; i++, c = c->next){
        op->saved[i].target = c->data;
        Status st = copy_liver(c->data, &op->saved[i].old);
        if(st != STATUS_OK){
            free_op(op);
            return st;
        }
    }
    return STATUS_OK;
}

// возвращает жителю старые значения
static void restore_liver(Liver *t, Liver *old){
    free(t->name);
    free(t->second_name);
    free(t->surname);
    t->name = old->name;
    t->second_name = old->second_name;
    t->surname = old->surname;
    t->birth_day = old->birth_day;
    t->birth_month = old->birth_month;
    t->birth_year = old->birth_year;
    t->salary = old->salary;
    t->gender = old->gender;
    free(old);
}

// выполняет операцию, обратную записи op
static Status apply_inverse(Node **head, Op *op){
    if(op->type == OP_ADD){
        Node **p = head;
        while(*p != NULL && (*p)->data != op->liver){
            p = &(*p)->next;
        }
        if(*p == NULL){ return STATUS_ERROR_VALUE; }
        Node *d = *p;
        *p = d->next;
        free_liver(d->data);
        free(d);
    }else if(op->type == OP_DELETE){
        Node *node = NULL;
        Status st = create_node(op->liver, &node);
        if(st != STATUS_OK){ return st; }
        insert_sorted(head, node);
        op->liver = NULL;                       // житель снова принадлежит списку
    }else{
        for(size_t i = 0; i < op->saved_count; i++){
            restore_liver(op->saved[i].target, op->saved[i].old);
            op->saved[i].old = NULL;
        }
        resort(head);                           // дата рождения могла измениться
    }
    return STATUS_OK;
}

// Отмена последних k модификаций; остальная история сохраняется
Status undo_changes(Node **head, History *h, size_t k, size_t *undone){
    if(head == NULL || h == NULL || undone == NULL){ return STATUS_ERROR_NULL; }
    if(k > h->count){ return STATUS_ERROR_VALUE; }
    *undone = 0;
    while(*undone < k){
        Op *op = &h->ops[h->count - 1];
        Status st = apply_inverse(head, op);
        if(st != STATUS_OK){ return st; }
        free_op(op);
        h->count--;
        (*undone)++;
    }
    return STATUS_OK;
}

static Status ask(const char *msg, char *buf, size_t n){
    printf("%s", msg);
    if(fgets(buf, (int)n, stdin) == NULL){
        return STATUS_ERROR_FILE;
    }
    for(size_t i = 0; buf[i] != '\0'; i++){
        if(buf[i] == '\n'){
            buf[i] = '\0';
            break;
        }
    }
    return STATUS_OK;
}

static void insert_sorted(Node **head, Node *node){
    Node **p = head;
    while(*p != NULL && compare_age_asc((*p)->data, node->data) <= 0){
        p = &(*p)->next;
    }
    node->next = *p;
    *p = node;
}

// после изменения даты рождения порядок мог нарушиться
static void resort(Node **head){
    Node *sorted = NULL;
    Node *cur = *head;
    while(cur != NULL){
        Node *next = cur->next;
        insert_sorted(&sorted, cur);
        cur = next;
    }
    *head = sorted;
}

static Status add_user(Node **head, Liver **added){
    const char *par[8] = {"second_name", "name", "surname", "birth_day", "birth_month", "birth_year", "gender", "salary"};
    const char *msg[8] = {"Фамилия: ", "Имя: ", "Отчество (можно пусто): ", "День: ", "Месяц: ", "Год: ", "Пол (M/W): ", "Доход: "};
    char buf[128];
    Liver *l = calloc(1, sizeof(*l));
    if(l == NULL){
        return STATUS_ERROR_MEMORY;
    }
    for(int i = 0; i < 8; i++){
        Status st = ask(msg[i], buf, sizeof(buf));
        if(st == STATUS_OK && i < 3){
            if(i < 2 && buf[0] == '\0'){
                st = STATUS_ERROR_VALUE;
            }
            for(size_t k = 0; st == STATUS_OK && buf[k] != '\0'; k++){
                if(!((buf[k] >= 'A' && buf[k] <= 'Z') || (buf[k] >= 'a' && buf[k] <= 'z'))){
                    st = STATUS_ERROR_VALUE;
                }
            }
        }
        if(st == STATUS_OK){
            st = apply_one_field(l, par[i], buf);
        }
        if(st != STATUS_OK){
            free_liver(l);
            return st;
        }
    }
    if(!valid_date(l->birth_day, l->birth_month, l->birth_year)){
        free_liver(l);
        return STATUS_ERROR_VALUE;
    }
    Node *node = NULL;
    Status st = create_node(l, &node);
    if(st != STATUS_OK){
        free_liver(l);
        return st;
    }
    insert_sorted(head, node);
    *added = l;
    return STATUS_OK;
}
static Status delete_user(Node **head, size_t number, Liver **removed){
    if(head == NULL || removed == NULL){
        return STATUS_ERROR_NULL;
    }
    Node **p = head;
    size_t i = 1;
    while(*p != NULL && i < number){
        p = &(*p)->next;
        i++;
    }
    if(number == 0 || *p == NULL){
        return STATUS_ERROR_VALUE;
    }
    Node *d = *p;
    *p = d->next;
    *removed = d->data;
    free(d);
    return STATUS_OK;
}

static void print_error(Status st){
    switch(st){
        case STATUS_ERROR_NULL:     fprintf(stderr, "Ошибка: нулевой указатель\n"); break;
        case STATUS_ERROR_VALUE:    fprintf(stderr, "Ошибка: некорректное значение\n"); break;
        case STATUS_ERROR_OVERFLOW: fprintf(stderr, "Ошибка: переполнение\n"); break;
        case STATUS_ERROR_MEMORY:   fprintf(stderr, "Ошибка: не хватило памяти\n"); break;
        case STATUS_ERROR_FILE:     fprintf(stderr, "Ошибка: файл или конец ввода\n"); break;
        default:                    fprintf(stderr, "Неизвестная ошибка\n"); break;
    }
}

//функция проверки файлов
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
    if(argc != 2 && argc != 3){
        printf("Подано некорректное колличество аргументов!\n");
        return 1;
    }
    char *file = argv[1];
    size_t file_size = 0;
    Status st_file = str_len(file, &file_size);
    if(st_file != STATUS_OK || file_size < 4){
        printf("Ошибка размера файла!\n");
        return 1;
    }
    if(argc == 2){
        if(file[file_size - 4] != '.' || file[file_size - 3] != 't' || file[file_size - 2] != 'x' || file[file_size - 1] != 't'){
            printf("Файл должен подаваться в расширении .txt\n");
            return 1;
        }
    }
    if(argc == 3){
        char *file_out = argv[2];
        size_t out_size = 0;
        Status st_file_out = str_len(file_out, &out_size);
        if(st_file_out != STATUS_OK || out_size < 4){
            printf("Ошибка размера выхода файла!\n");
            return 1;
        }
        if(file[file_size - 4] != '.' || file[file_size - 3] != 't' || file[file_size - 2] != 'x' || file[file_size - 1] != 't'
        || file_out[out_size - 4] != '.' || file_out[out_size - 3] != 't' || file_out[out_size - 2] != 'x' || file_out[out_size - 1] != 't'){
            printf("Файлы должны подаваться в расщирении .txt !\n");
            return 1;
        }
    }

    // сообщения об ошибках чтения пишутся во второй аргумент или в errors.txt
    const char *errname = (argc == 3) ? argv[2] : "errors.txt";

    {
        int same = 0;
        Status st_same = check_same_file(file, errname, &same);
        if(st_same != STATUS_OK){
            print_error(st_same);
            return 1;
        }
        if(same){
            printf("Входной и выходной файлы не должны совпадать!\n");
            return 1;
        }
    }

    Liver **arr = NULL;
    size_t n = 0;
    Status st1 = read_livers(file, errname, &arr, &n);
    if(st1 != STATUS_OK){
        print_error(st1);
        return 1;
    }
    st1 = insertion_sort_by_age(arr, n);
    Node *list = NULL;
    if(st1 == STATUS_OK){
        st1 = array_to_list(arr, n, &list);
    }
    if(st1 != STATUS_OK){
        print_error(st1);
        for(size_t i = 0; i < n; i++){
            free_liver(arr[i]);
        }
        free(arr);
        return 1;
    }
    free(arr);                       // сами жители теперь принадлежат списку

    History hist = {NULL, 0, 0};
    char buf[128];
    char par[64];
    char val[128];
    int running = 1;
    while(running){
        printf("\n[модификаций: %zu]\n1 - показать\n2 - поиск\n3 - добавить\n4 - изменить\n5 - удалить\n6 - выгрузить в файл\n7 - отмена N/2\n0 - выход\n", hist.count);
        if(ask("Выбор: ", buf, sizeof(buf)) != STATUS_OK){
            break;
        }
        int choice = 0;
        if(!parse_int_strict(buf, &choice)){
            printf("Нужен номер пункта\n");
            continue;
        }
        st1 = STATUS_OK;
        if(choice == 0){
            running = 0;
        }else if(choice == 1){
            size_t i = 1;
            for(const Node *c = list; c != NULL; c = c->next){
                printf("%zu) ", i++);
                print_liver_full(stdout, c->data);
            }
            if(list == NULL){ printf("Список пуст\n"); }
        }else if(choice == 2){
            st1 = ask("Поле (name, second_name, surname, gender, birth_day, birth_month, birth_year, salary): ", par, sizeof(par));
            if(st1 == STATUS_OK){ st1 = ask("Значение: ", val, sizeof(val)); }
            if(st1 == STATUS_OK){ st1 = ask("Файл для результата: ", buf, sizeof(buf)); }
            if(st1 == STATUS_OK){
                int same = 0;
                st1 = check_same_file(file, buf, &same);
                if(st1 == STATUS_OK && same){
                    printf("Нельзя писать результат во входной файл!\n");
                }else if(st1 == STATUS_OK){
                    st1 = search_and_print(par, val, &list, buf);
                }
            }
                    }else if(choice == 3){
            st1 = history_reserve(&hist);
            if(st1 == STATUS_OK){
                Liver *added = NULL;
                st1 = add_user(&list, &added);
                if(st1 == STATUS_OK){
                    Op op = {OP_ADD, added, NULL, 0};
                    history_push(&hist, op);
                }
            }
        }else if(choice == 4 || choice == 5){
            int num = 0;
            st1 = ask("Номер жителя (для изменения 0 - все): ", buf, sizeof(buf));
            if(st1 == STATUS_OK && !parse_int_strict(buf, &num)){
                st1 = STATUS_ERROR_VALUE;
            }
            if(st1 == STATUS_OK && choice == 4){
                st1 = ask("Поле: ", par, sizeof(par));
                if(st1 == STATUS_OK){ st1 = ask("Новое значение: ", val, sizeof(val)); }
            }
            if(st1 == STATUS_OK){
                st1 = history_reserve(&hist);
            }
            if(st1 == STATUS_OK){
                Op op = {OP_CHANGE, NULL, NULL, 0};
                if(choice == 4){
                    st1 = save_for_change(list, (size_t)num, &op);
                    if(st1 == STATUS_OK){
                        st1 = change_user_field(&list, par, val, (size_t)num);
                        if(st1 == STATUS_OK){
                            resort(&list);
                            history_push(&hist, op);
                        }else{
                            apply_inverse(&list, &op);   // возвращаем старые значения
                            free_op(&op);
                        }
                    }
                }else{
                    Liver *removed = NULL;
                    st1 = delete_user(&list, (size_t)num, &removed);
                    if(st1 == STATUS_OK){
                        op.type = OP_DELETE;
                        op.liver = removed;
                        history_push(&hist, op);
                    }
                }
            }
        }else if(choice == 6){
            st1 = ask("Путь к файлу: ", buf, sizeof(buf));
            if(st1 == STATUS_OK){
                int same = 0;
                st1 = check_same_file(file, buf, &same);
                if(st1 == STATUS_OK && same){
                    printf("Нельзя выгружать во входной файл!\n");
                }else if(st1 == STATUS_OK){
                    FILE *f = fopen(buf, "w");
                    if(f == NULL){
                        st1 = STATUS_ERROR_FILE;
                    }else{
                        for(const Node *c = list; c != NULL; c = c->next){
                            print_liver_full(f, c->data);
                        }
                        fclose(f);
                    }
                }
            }
            }else if(choice == 7){
            size_t undone = 0;
            int mode = 0;
            st1 = ask("1 - отменить 1 модификацию, 2 - отменить N/2: ", buf, sizeof(buf));
            if(st1 == STATUS_OK && (!parse_int_strict(buf, &mode) || (mode != 1 && mode != 2))){
                st1 = STATUS_ERROR_VALUE;
            }
            if(st1 == STATUS_OK){
                size_t k = 0;
                if(mode == 1){
                    k = (hist.count > 0) ? 1 : 0;
                }else{
                    k = hist.count / 2;
                }
                st1 = undo_changes(&list, &hist, k, &undone);
            }
            if(st1 == STATUS_OK){
                printf("Отменено: %zu\n", undone);
            }
        }else{
            printf("Нет такого пункта\n");
        }
        if(st1 != STATUS_OK){
            print_error(st1);
            if(st1 == STATUS_ERROR_FILE && choice != 6 && choice != 2){
                running = 0;             // конец ввода
            }
        }
    }
    history_free(&hist);
    free_list(list);
    return 0;
}

