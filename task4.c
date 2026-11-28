#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>

typedef enum{
    STATUS_OK,
    STATUS_ERROR_VALUE,
    STATUS_ERROR_NULL,
    STATUS_ERROR_MEMORY,
    STATUS_ERROR_FILE,
    STATUS_ERROR_OVERFLOW
}Status;

typedef struct{
    char *name;
    size_t size;
    size_t importance;
}File;

typedef struct{
    File **files;            // указатели на выбранные файлы (сами файлы принадлежат входному массиву)
    size_t count;
    size_t total_size;
    size_t total_importance;
}FinalRes;

// file_list: массив из n файлов, capacity: вместимость накопителя
Status choose_files(const File *file_list, size_t n, size_t capacity, FinalRes *out){
    if(file_list == NULL || out == NULL){
        return STATUS_ERROR_NULL;
    }
    if(n == 0){
        return STATUS_ERROR_VALUE;
    }

    // пустой результат по умолчанию (запишется в *out только при успехе)
    FinalRes res;
    res.files = NULL;
    res.count = 0;
    res.total_size = 0;
    res.total_importance = 0;

    // размер таблицы (n + 1) * (capacity + 1) ячеек типа size_t, проверяем переполнение
    if(capacity > SIZE_MAX - 1){
        return STATUS_ERROR_OVERFLOW;
    }
    size_t cols = capacity + 1;
    if(n > SIZE_MAX - 1){
        return STATUS_ERROR_OVERFLOW;
    }
    size_t rows = n + 1;
    if(rows > SIZE_MAX / cols){
        return STATUS_ERROR_OVERFLOW;
    }
    size_t cells = rows * cols;
    if(cells > SIZE_MAX / sizeof(size_t)){
        return STATUS_ERROR_OVERFLOW;
    }

    size_t *dp = calloc(cells, sizeof(*dp));        // нули: первая строка и первый столбец
    if(dp == NULL){
        return STATUS_ERROR_MEMORY;
    }

    // заполнение таблицы: dp[i][w] - максимум важности из первых i файлов при вместимости w
    for(size_t i = 1; i <= n; i++){
        size_t fsize = file_list[i - 1].size;
        size_t fimp = file_list[i - 1].importance;
        for(size_t w = 0; w <= capacity; w++){
            size_t best = dp[(i - 1) * cols + w];          // файл не берём
            if(fsize <= w){
                size_t prev = dp[(i - 1) * cols + (w - fsize)];
                if(prev > SIZE_MAX - fimp){
                    free(dp);
                    return STATUS_ERROR_OVERFLOW;           // сумма важностей не помещается
                }
                size_t with = prev + fimp;                  // файл берём
                if(with > best){
                    best = with;
                }
            }
            dp[i * cols + w] = best;
        }
    }

    // выбранные файлы: максимум n указателей
    File **chosen = malloc(n * sizeof(*chosen));
    if(chosen == NULL){
        free(dp);
        return STATUS_ERROR_MEMORY;
    }

    // восстановление с конца
    size_t count = 0;
    size_t w = capacity;
    for(size_t i = n; i >= 1; i--){
        if(dp[i * cols + w] != dp[(i - 1) * cols + w]){
            chosen[count] = (File *)&file_list[i - 1];
            count++;
            w -= file_list[i - 1].size;                     // size <= w гарантировано таблицей
            res.total_size += file_list[i - 1].size;
        }
    }
    res.total_importance = dp[n * cols + capacity];
    free(dp);

    // сейчас chosen идёт от последнего файла к первому: разворачиваем, чтобы порядок был как во вводе
    for(size_t k = 0; k < count / 2; k++){
        File *tmp = chosen[k];
        chosen[k] = chosen[count - 1 - k];
        chosen[count - 1 - k] = tmp;
    }

    if(count == 0){
        free(chosen);
        chosen = NULL;
    }
    res.files = chosen;
    res.count = count;
    *out = res;
    return STATUS_OK;
}

void free_files(File *files, size_t n) {
    if (files == NULL) {
        return;
    }
    for (size_t i = 0; i < n; i++) {
        free(files[i].name);
        files[i].name = NULL;
    }
    free(files);
}

static int is_duplicate_name(const File *files, size_t count, const char *name) {
    if (files == NULL || name == NULL) {
        return 0;
    }
    for (size_t j = 0; j < count; j++) {
        if (files[j].name != NULL && strcmp(files[j].name, name) == 0) {
            return 1;
        }
    }
    return 0;
}

static Status skip_rest_of_line_and_check(void) {
    int ch;
    int bad_token = 0;

    while ((ch = getchar()) != EOF && ch != '\n') {
        if (!isspace((unsigned char)ch)) {
            bad_token = 1;
        }
    }

    if (bad_token) {
        return STATUS_ERROR_VALUE;
    }
    return STATUS_OK;
}

static Status read_token_word(char **out_word) {
    size_t cap = 64;
    size_t len = 0;
    char *buf = (char *)malloc(cap);
    if (buf == NULL) {
        return STATUS_ERROR_MEMORY;
    }

    int ch;
    while ((ch = getchar()) != EOF && isspace((unsigned char)ch)) {
    }

    if (ch == EOF) {
        free(buf);
        return STATUS_ERROR_VALUE;
    }

    while (ch != EOF && !isspace((unsigned char)ch)) {
        if (len + 1 >= cap) {
            if (cap > SIZE_MAX / 2) {
                free(buf);
                return STATUS_ERROR_OVERFLOW;
            }
            size_t new_cap = cap * 2;
            char *tmp = (char *)realloc(buf, new_cap);
            if (tmp == NULL) {
                free(buf);
                return STATUS_ERROR_MEMORY;
            }
            buf = tmp;
            cap = new_cap;
        }
        buf[len++] = (char)ch;
        ch = getchar();
    }

    buf[len] = '\0';
    *out_word = buf;
    return STATUS_OK;
}

Status read_input(File **out_files, size_t *out_n, size_t *out_capacity) {
    if (out_files == NULL || out_n == NULL || out_capacity == NULL) {
        return STATUS_ERROR_NULL;
    }

    long long n_tmp = 0;
    long long cap_tmp = 0;

    if (scanf("%lld %lld", &n_tmp, &cap_tmp) != 2) {
        return STATUS_ERROR_VALUE;
    }
    if (skip_rest_of_line_and_check() != STATUS_OK) {
        return STATUS_ERROR_VALUE;
    }
    if (n_tmp <= 0 || cap_tmp < 0) {
        return STATUS_ERROR_VALUE;
    }
    if ((unsigned long long)n_tmp > (unsigned long long)SIZE_MAX ||
        (unsigned long long)cap_tmp > (unsigned long long)SIZE_MAX) {
        return STATUS_ERROR_OVERFLOW;
    }

    size_t n = (size_t)n_tmp;
    size_t capacity = (size_t)cap_tmp;

    if (n > SIZE_MAX / sizeof(File)) {
        return STATUS_ERROR_OVERFLOW;
    }

    File *files = (File *)calloc(n, sizeof(File));
    if (files == NULL) {
        return STATUS_ERROR_MEMORY;
    }

    for (size_t i = 0; i < n; i++) {
        char *name = NULL;
        Status st = read_token_word(&name);
        if (st != STATUS_OK) {
            free_files(files, i);
            return st;
        }

        if (is_duplicate_name(files, i, name)) {
            free(name);
            free_files(files, i);
            return STATUS_ERROR_VALUE;
        }

        long long size_tmp = 0;
        long long imp_tmp = 0;

        if (scanf("%lld %lld", &size_tmp, &imp_tmp) != 2) {
            free(name);
            free_files(files, i);
            return STATUS_ERROR_VALUE;
        }
        if (skip_rest_of_line_and_check() != STATUS_OK) {
            free(name);
            free_files(files, i);
            return STATUS_ERROR_VALUE;
        }
        if (size_tmp <= 0 || imp_tmp < 0) {
            free(name);
            free_files(files, i);
            return STATUS_ERROR_VALUE;
        }
        if ((unsigned long long)size_tmp > (unsigned long long)SIZE_MAX ||
            (unsigned long long)imp_tmp > (unsigned long long)SIZE_MAX) {
            free(name);
            free_files(files, i);
            return STATUS_ERROR_OVERFLOW;
        }

        files[i].name = name;
        files[i].size = (size_t)size_tmp;
        files[i].importance = (size_t)imp_tmp;
    }

    *out_files = files;
    *out_n = n;
    *out_capacity = capacity;
    return STATUS_OK;
}

static void free_result(FinalRes *res) {
    if (res == NULL) {
        return;
    }
    free(res->files);
    res->files = NULL;
    res->count = 0;
    res->total_size = 0;
    res->total_importance = 0;
}

static Status print_result(const FinalRes *res) {
    if (res == NULL) {
        return STATUS_ERROR_NULL;
    }
    if (res->count > 0 && res->files == NULL) {
        return STATUS_ERROR_NULL;
    }

    printf("TOTAL_SIZE %zu\n", res->total_size);
    printf("TOTAL_IMPORTANCE %zu\n", res->total_importance);
    printf("FILES %zu\n", res->count);

    for (size_t i = 0; i < res->count; i++) {
        if (res->files[i] == NULL || res->files[i]->name == NULL) {
            return STATUS_ERROR_NULL;
        }
        printf("%s\n", res->files[i]->name);
    }

    return STATUS_OK;
}

static void print_status_error(Status st) {
    switch (st) {
        case STATUS_OK:
            break;
        case STATUS_ERROR_VALUE:
            fprintf(stderr, "Ошибка: некорректные входные данные или параметры.\n");
            break;
        case STATUS_ERROR_NULL:
            fprintf(stderr, "Ошибка: передан нулевой указатель.\n");
            break;
        case STATUS_ERROR_MEMORY:
            fprintf(stderr, "Ошибка: не удалось выделить память.\n");
            break;
        case STATUS_ERROR_FILE:
            fprintf(stderr, "Ошибка: ошибка работы с файлом.\n");
            break;
        case STATUS_ERROR_OVERFLOW:
            fprintf(stderr, "Ошибка: переполнение при вычислениях или вводе.\n");
            break;
        default:
            fprintf(stderr, "Ошибка: неизвестный статус (%d).\n", (int)st);
            break;
    }
}

int main(void) {
    File *files = NULL;
    size_t n = 0;
    size_t capacity = 0;

    Status st = read_input(&files, &n, &capacity);
    if (st != STATUS_OK) {
        print_status_error(st);
        return 1;
    }

    FinalRes res;
    res.files = NULL;
    res.count = 0;
    res.total_size = 0;
    res.total_importance = 0;

    st = choose_files(files, n, capacity, &res);
    if (st != STATUS_OK) {
        print_status_error(st);
        free_files(files, n);
        return 1;
    }

    st = print_result(&res);
    if (st != STATUS_OK) {
        print_status_error(st);
        free_result(&res);
        free_files(files, n);
        return 1;
    }

    free_result(&res);
    free_files(files, n);
    return 0;
}