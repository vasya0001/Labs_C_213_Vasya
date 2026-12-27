#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdarg.h>
#include <math.h>

typedef enum{
    STATUS_OK,
    STATUS_ERROR_VALUE,
    STATUS_ERROR_NULL,
    STATUS_ERROR_MEMORY,
    STATUS_ERROR_OVERFLOW,
}Status;

//Вектор - координаты хранятся в массиве из n чисел
typedef struct{
    double *coords;
} Vector;

//Результат для одной нормы - индексы самых длинных векторов (в порядке передачи)
typedef struct{
    size_t *indices;
    size_t count;
} NormResult;

//Универсальный тип указателя на функцию
typedef void (*GenericFunc)(void);

//Реальный тип функции нормы: x - координаты, n - размерность,
//param - параметр нормы, epsilon - точность сравнения
typedef Status (*NormFunc)(const double *x, size_t n, const void *param, double epsilon, double *result);

//Норма max|x_j|
Status norm_inf(const double *x, size_t n, const void *param, double epsilon, double *result){
    (void)param;
    (void)epsilon;
    if(x == NULL || result == NULL){
        return STATUS_ERROR_NULL;
    }
    if(n == 0){
        return STATUS_ERROR_VALUE;
    }
    double max = fabs(x[0]);
    for(size_t j = 1; j < n; j++){
        if(fabs(x[j]) - max > epsilon){
            max = fabs(x[j]);
        }
    }
    *result = max;
    return STATUS_OK;
}

//Норма (sum |x_j|^p)^(1/p)
Status norm_p(const double *x, size_t n, const void *param, double epsilon, double *result){
    if(x == NULL || param == NULL || result == NULL){
        return STATUS_ERROR_NULL;
    }
    if(n == 0){
        return STATUS_ERROR_VALUE;
    }
    double p = *(const double *)param;
    if(!isfinite(p) || p < 1.0 - epsilon){
        return STATUS_ERROR_VALUE;
    }
    double sum = 0.0;
    for(size_t j = 0; j < n; j++){
        sum += pow(fabs(x[j]), p);
    }
    double r = pow(sum, 1.0 / p);
    if(!isfinite(r)){
        return STATUS_ERROR_OVERFLOW;
    }
    *result = r;
    return STATUS_OK;
}

//Норма sqrt((Ax, x)), param - матрица A (n*n по строкам, тип double),
//перед вычислением проверяется, что A симметрична и положительно определена
Status norm_a(const double *x, size_t n, const void *param, double epsilon, double *result){
    if(x == NULL || param == NULL || result == NULL){
        return STATUS_ERROR_NULL;
    }
    if(n == 0){
        return STATUS_ERROR_VALUE;
    }
    if(n > SIZE_MAX / n / sizeof(double)){
        return STATUS_ERROR_OVERFLOW;
    }
    const double *a = (const double *)param;
    double *l = malloc(n * n * sizeof(*l));
    if(l == NULL){
        return STATUS_ERROR_MEMORY;
    }
    Status status = STATUS_OK;
    for(size_t i = 0; i < n && status == STATUS_OK; i++){
        for(size_t j = 0; j <= i && status == STATUS_OK; j++){
            if(fabs(a[i * n + j] - a[j * n + i]) > epsilon){
                status = STATUS_ERROR_VALUE;
            }
            else{
                double sum = a[i * n + j];
                for(size_t k = 0; k < j; k++){
                    sum -= l[i * n + k] * l[j * n + k];
                }
                if(i == j){
                    if(sum <= epsilon){
                        status = STATUS_ERROR_VALUE;
                    }
                    else{
                        l[i * n + i] = sqrt(sum);
                    }
                }
                else{
                    l[i * n + j] = sum / l[j * n + j];
                }
            }
        }
    }
    free(l);
    if(status != STATUS_OK){
        return status;
    }
    double sum = 0.0;
    for(size_t i = 0; i < n; i++){
        double row = 0.0;
        for(size_t j = 0; j < n; j++){
            row += a[i * n + j] * x[j];
        }
        sum += row * x[i];
    }
    double r = sqrt(sum);
    if(!isfinite(r)){
        return STATUS_ERROR_OVERFLOW;
    }
    *result = r;
    return STATUS_OK;
}
//размерность - сколько векторов - сколько норм - eps - results
Status longest_vectors(size_t n, size_t vec_count, size_t norm_count, double epsilon, NormResult *results, ...){
    if(results == NULL){
        return STATUS_ERROR_NULL;
    }
    if(n == 0 || vec_count == 0 || norm_count == 0 || epsilon < 0.0){
        return STATUS_ERROR_VALUE;
    }
    if(vec_count > SIZE_MAX / sizeof(Vector) || vec_count > SIZE_MAX / sizeof(double) ||
       vec_count > SIZE_MAX / sizeof(size_t) || norm_count > SIZE_MAX / sizeof(GenericFunc) ||
       norm_count > SIZE_MAX / sizeof(const void *)){
        return STATUS_ERROR_OVERFLOW;
    }
    for(size_t k = 0; k < norm_count; k++){
        results[k].indices = NULL;
        results[k].count = 0;
    }
    Vector *vectors = malloc(vec_count * sizeof(*vectors));
    double *norms = malloc(vec_count * sizeof(*norms));
    GenericFunc *funcs = malloc(norm_count * sizeof(*funcs));
    const void **params = malloc(norm_count * sizeof(*params));
    if(vectors == NULL || norms == NULL || funcs == NULL || params == NULL){
        free(vectors);
        free(norms);
        free(funcs);
        free(params);
        return STATUS_ERROR_MEMORY;
    }
    //читаем переменные аргументы
    va_list args;
    va_start(args, results);
    for(size_t i = 0; i < vec_count; i++){
        vectors[i] = va_arg(args, Vector);
    }
    for(size_t k = 0; k < norm_count; k++){
        funcs[k] = va_arg(args, GenericFunc);
        params[k] = va_arg(args, const void *);
    }
    va_end(args);

    Status status = STATUS_OK;
    //валидация векторов
    for(size_t i = 0; i < vec_count && status == STATUS_OK; i++){
        if(vectors[i].coords == NULL){
            status = STATUS_ERROR_NULL;
        }
        for(size_t j = 0; j < n && status == STATUS_OK; j++){
            if(!isfinite(vectors[i].coords[j])){
                status = STATUS_ERROR_VALUE;
            }
        }
    }
    //для каждой нормы ищем самые длинные векторы
    for(size_t k = 0; k < norm_count && status == STATUS_OK; k++){
        if(funcs[k] == NULL){
            status = STATUS_ERROR_NULL;
            continue;
        }
        double max = 0.0;
        for(size_t i = 0; i < vec_count && status == STATUS_OK; i++){
            //возвращаем универсальный указатель к реальному типу и вызываем
            status = ((NormFunc)funcs[k])(vectors[i].coords, n, params[k], epsilon, &norms[i]);
            if(status == STATUS_OK && (i == 0 || norms[i] - max > epsilon)){
                max = norms[i];
            }
        }
        if(status != STATUS_OK){
            continue;
        }
        size_t matches = 0;
        for(size_t i = 0; i < vec_count; i++){
            if(fabs(norms[i] - max) <= epsilon){
                matches++;
            }
        }
        size_t *indices = malloc(matches * sizeof(*indices));
        if(indices == NULL){
            status = STATUS_ERROR_MEMORY;
            continue;
        }
        size_t pos = 0;
        for(size_t i = 0; i < vec_count; i++){
            if(fabs(norms[i] - max) <= epsilon){
                indices[pos++] = i;
            }
        }
        results[k].indices = indices;
        results[k].count = matches;
    }
    if(status != STATUS_OK){
        for(size_t k = 0; k < norm_count; k++){
            free(results[k].indices);
            results[k].indices = NULL;
            results[k].count = 0;
        }
    }
    free(vectors);
    free(norms);
    free(funcs);
    free(params);
    return status;
}

int main(void){
    //демонстрация: пространство dIm = 3, 4 вектора, 3 нормы
    const size_t n = 3;
    const double epsilon = 1e-9;
    double c0[3] = {1.0, -3.0, 2.0};
    double c1[3] = {3.0, 0.0, 1.0};
    double c2[3] = {0.0, 1.0, -2.0};
    double c3[3] = {-3.0, 2.0, 1.0};
    Vector all[4] = {{c0}, {c1}, {c2}, {c3}};
    double p = 2.0;
    double matrix[9] = {2.0, 1.0, 0.0,
                        1.0, 2.0, 1.0,
                        0.0, 1.0, 2.0};
    const char *names[3] = {"max-норма", "p-норма (p=2)", "A-норма"};
    NormResult results[3];

    Status status = longest_vectors(n, 4, 3, epsilon, results,
                                    all[0], all[1], all[2], all[3],
                                    (GenericFunc)norm_inf, (const void *)NULL,
                                    (GenericFunc)norm_p, (const void *)&p,
                                    (GenericFunc)norm_a, (const void *)matrix);
    switch(status){
        case STATUS_OK:
            break;
        case STATUS_ERROR_VALUE:
            fprintf(stderr, "Ошибка: некорректные данные\n");
            return 1;
        case STATUS_ERROR_NULL:
            fprintf(stderr, "Ошибка: пустой указатель\n");
            return 1;
        case STATUS_ERROR_MEMORY:
            fprintf(stderr, "Ошибка: не хватает памяти\n");
            return 1;
        case STATUS_ERROR_OVERFLOW:
            fprintf(stderr, "Ошибка: переполнение\n");
            return 1;
    }
    for(size_t k = 0; k < 3; k++){
        printf("%s, самые длинные векторы:\n", names[k]);
        for(size_t t = 0; t < results[k].count; t++){
            size_t idx = results[k].indices[t];
            printf("  v%zu = (", idx);
            for(size_t j = 0; j < n; j++){
                printf(j + 1 < n ? "%g, " : "%g", all[idx].coords[j]);
            }
            printf(")\n");
        }
        free(results[k].indices);
    }
    return 0;
}