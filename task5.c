#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <limits.h>

typedef enum{
    STATUS_OK,
    STATUS_ERROR_VALUE,
    STATUS_ERROR_MEMORY,
    STATUS_ERROR_NULL,
    STATUS_ERROR_OVERFLOW
}Status;

Status str_len(const char *str, size_t *result){
    if(str == NULL || result == NULL){
        return STATUS_ERROR_NULL;
    }
    size_t len = 0;
    while(str[len] != '\0'){
        len++;
    }
    *result = len;
    return STATUS_OK;
}

// новая строка: str + один символ
Status append_char(const char *str, char symbol, char **result_str){
    if(str == NULL || result_str == NULL){
        return STATUS_ERROR_NULL;
    }
    size_t len = 0;
    Status st = str_len(str, &len);
    if(st != STATUS_OK){
        return st;
    }
    if(len > SIZE_MAX - 2){
        return STATUS_ERROR_OVERFLOW;
    }
    char *tmp = malloc((len + 2) * sizeof(*tmp));
    if(tmp == NULL){
        return STATUS_ERROR_MEMORY;
    }
    for(size_t i = 0; i < len; i++){
        tmp[i] = str[i];
    }
    tmp[len] = symbol;
    tmp[len + 1] = '\0';
    *result_str = tmp;
    return STATUS_OK;
}

// новая строка: str + sup_string
Status append_str(const char *str, const char *sup_string, char **res_str){
    if(str == NULL || sup_string == NULL || res_str == NULL){
        return STATUS_ERROR_NULL;
    }
    size_t len = 0;
    Status st = str_len(str, &len);
    if(st != STATUS_OK){
        return st;
    }
    size_t len2 = 0;
    st = str_len(sup_string, &len2);
    if(st != STATUS_OK){
        return st;
    }
    if(len > SIZE_MAX - len2 - 1){
        return STATUS_ERROR_OVERFLOW;
    }
    char *tmp = malloc((len + len2 + 1) * sizeof(*tmp));
    if(tmp == NULL){
        return STATUS_ERROR_MEMORY;
    }
    for(size_t i = 0; i < len; i++){
        tmp[i] = str[i];
    }
    for(size_t i = 0; i < len2; i++){
        tmp[len + i] = sup_string[i];
    }
    tmp[len + len2] = '\0';
    *res_str = tmp;
    return STATUS_OK;
}

// строка (строчные буквы) в число; основание вне 2..36 становится 10
Status to_ten_low(const char *str, int base, long long *result){
    if(str == NULL || result == NULL){
        return STATUS_ERROR_NULL;
    }
    if(base < 2 || base > 36){
        base = 10;
    }
    size_t len = 0;
    Status st = str_len(str, &len);
    if(st != STATUS_OK){
        return st;
    }
    if(len == 0){
        return STATUS_ERROR_VALUE;
    }
    long long b = (long long)base;
    long long value = 0;
    for(size_t i = 0; i < len; i++){
        long long digit;
        if(str[i] >= '0' && str[i] <= '9'){
            digit = (long long)(str[i] - '0');
        }else if(str[i] >= 'a' && str[i] <= 'z'){
            digit = (long long)(str[i] - 'a') + 10;
        }else{
            return STATUS_ERROR_VALUE;
        }
        if(digit >= b){
            return STATUS_ERROR_VALUE;
        }
        if(value > (LLONG_MAX - digit) / b){
            return STATUS_ERROR_OVERFLOW;
        }
        value = value * b + digit;
    }
    *result = value;
    return STATUS_OK;
}

// то же для заглавных букв
Status to_ten_high(const char *str, int base, long long *result){
    if(str == NULL || result == NULL){
        return STATUS_ERROR_NULL;
    }
    if(base < 2 || base > 36){
        base = 10;
    }
    size_t len = 0;
    Status st = str_len(str, &len);
    if(st != STATUS_OK){
        return st;
    }
    if(len == 0){
        return STATUS_ERROR_VALUE;
    }
    long long b = (long long)base;
    long long value = 0;
    for(size_t i = 0; i < len; i++){
        long long digit;
        if(str[i] >= '0' && str[i] <= '9'){
            digit = (long long)(str[i] - '0');
        }else if(str[i] >= 'A' && str[i] <= 'Z'){
            digit = (long long)(str[i] - 'A') + 10;
        }else{
            return STATUS_ERROR_VALUE;
        }
        if(digit >= b){
            return STATUS_ERROR_VALUE;
        }
        if(value > (LLONG_MAX - digit) / b){
            return STATUS_ERROR_OVERFLOW;
        }
        value = value * b + digit;
    }
    *result = value;
    return STATUS_OK;
}

// дамп байтов в двоичной записи через пробел
Status dump_bytes(const void *data, size_t size, char **result){
    if(data == NULL || result == NULL){
        return STATUS_ERROR_NULL;
    }
    if(size == 0 || size > 64){
        return STATUS_ERROR_VALUE;
    }
    const unsigned char *bytes = (const unsigned char *)data;
    size_t total = size * 8 + (size - 1) + 1;
    char *res = malloc(total * sizeof(*res));
    if(res == NULL){
        return STATUS_ERROR_MEMORY;
    }
    size_t pos = 0;
    for(size_t i = 0; i < size; i++){
        if(i > 0){
            res[pos] = ' ';
            pos++;
        }
        for(int bit = 7; bit >= 0; bit--){
            res[pos] = ((bytes[i] >> bit) & 1) ? '1' : '0';
            pos++;
        }
    }
    res[pos] = '\0';
    *result = res;
    return STATUS_OK;
}

// дописать символ в *out (старая строка освобождается)
Status out_char(char **out, char c){
    char *next = NULL;
    Status st = append_char(*out, c, &next);
    if(st != STATUS_OK){
        return st;
    }
    free(*out);
    *out = next;
    return STATUS_OK;
}

// дописать строку piece в *out; piece освобождается всегда
Status out_piece(char **out, char *piece){
    char *next = NULL;
    Status st = append_str(*out, piece, &next);
    free(piece);
    if(st != STATUS_OK){
        return st;
    }
    free(*out);
    *out = next;
    return STATUS_OK;
}

// число в систему base (вне 2..36 это 10); upper = 1: заглавные буквы
Status num_to_base(long long n, int base, int upper, char **result){
    if(result == NULL){
        return STATUS_ERROR_NULL;
    }
    if(base < 2 || base > 36){
        base = 10;
    }
    const char *digits = upper ? "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                               : "0123456789abcdefghijklmnopqrstuvwxyz";
    int negative = (n < 0);
    unsigned long long m = negative ? (0ULL - (unsigned long long)n)
                                    : (unsigned long long)n;
    unsigned long long b = (unsigned long long)base;
    char buf[70];
    size_t pos = 0;
    if(m == 0){
        buf[pos] = '0';
        pos++;
    }
    while(m > 0){
        buf[pos] = digits[m % b];
        pos++;
        m /= b;
    }
    if(negative){
        buf[pos] = '-';
        pos++;
    }
    char *res = malloc((pos + 1) * sizeof(*res));
    if(res == NULL){
        return STATUS_ERROR_MEMORY;
    }
    for(size_t i = 0; i < pos; i++){
        res[i] = buf[pos - 1 - i];
    }
    res[pos] = '\0';
    *result = res;
    return STATUS_OK;
}

// римские цифры, 1..3999
Status to_roman(int n, char **result){
    if(result == NULL){
        return STATUS_ERROR_NULL;
    }
    if(n <= 0 || n > 3999){
        return STATUS_ERROR_VALUE;
    }
    const int values[13] = {1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1};
    const char *syms[13] = {"M", "CM", "D", "CD", "C", "XC", "L", "XL", "X", "IX", "V", "IV", "I"};
    char buf[32];
    size_t pos = 0;
    for(int k = 0; k < 13; k++){
        while(n >= values[k]){
            for(size_t j = 0; syms[k][j] != '\0'; j++){
                buf[pos] = syms[k][j];
                pos++;
            }
            n -= values[k];
        }
    }
    char *res = malloc((pos + 1) * sizeof(*res));
    if(res == NULL){
        return STATUS_ERROR_MEMORY;
    }
    for(size_t i = 0; i < pos; i++){
        res[i] = buf[i];
    }
    res[pos] = '\0';
    *result = res;
    return STATUS_OK;
}

// представление Цекендорфа: от младшего числа Фибоначчи к старшему + завершающая 1
Status to_zeckendorf(unsigned int n, char **result){
    if(result == NULL){
        return STATUS_ERROR_NULL;
    }
    unsigned long long fib[48];
    fib[0] = 1;
    fib[1] = 2;
    for(int k = 2; k < 48; k++){
        fib[k] = fib[k - 1] + fib[k - 2];
    }
    int cnt = 0;                          // сколько чисел Фибоначчи не больше n
    while(cnt < 48 && fib[cnt] <= (unsigned long long)n){
        cnt++;
    }
    char bits[48];
    unsigned long long rest = n;
    for(int k = cnt - 1; k >= 0; k--){
        if(fib[k] <= rest){
            bits[k] = '1';
            rest -= fib[k];
        }else{
            bits[k] = '0';
        }
    }
    char *res = malloc((size_t)cnt + 2);
    if(res == NULL){
        return STATUS_ERROR_MEMORY;
    }
    for(int k = 0; k < cnt; k++){
        res[k] = bits[k];
    }
    res[cnt] = '1';
    res[cnt + 1] = '\0';
    *result = res;
    return STATUS_OK;
}

// разбор шаблона; результат строка в куче
Status format_all(const char *format, va_list *args, char **result, size_t *len){
    if(format == NULL || args == NULL || result == NULL || len == NULL){
        return STATUS_ERROR_NULL;
    }
    char *out = malloc(1);
    if(out == NULL){
        return STATUS_ERROR_MEMORY;
    }
    out[0] = '\0';

    Status st = STATUS_OK;
    size_t i = 0;
    while(format[i] != '\0' && st == STATUS_OK){
        if(format[i] != '%'){
            st = out_char(&out, format[i]);
            i++;
            continue;
        }
        char c1 = format[i + 1];
        if(c1 == '\0'){
            st = STATUS_ERROR_VALUE;
            break;
        }
        if(c1 == '%'){
            st = out_char(&out, '%');
            i += 2;
            continue;
        }
        if(c1 == 'd' || c1 == 'c' || c1 == 's'){
            if(c1 == 'd'){
                int v = va_arg(*args, int);
                char *piece = NULL;
                st = num_to_base(v, 10, 0, &piece);
                if(st == STATUS_OK){
                    st = out_piece(&out, piece);
                }
            }else if(c1 == 'c'){
                int v = va_arg(*args, int);
                st = out_char(&out, (char)v);
            }else{
                const char *s = va_arg(*args, const char *);
                char *next = NULL;
                st = (s == NULL) ? STATUS_ERROR_NULL : append_str(out, s, &next);
                if(st == STATUS_OK){
                    free(out);
                    out = next;
                }
            }
            i += 2;
            continue;
        }
        char c2 = format[i + 2];
        if(c2 == '\0'){
            st = STATUS_ERROR_VALUE;
            break;
        }

        char *piece = NULL;
        if(c1 == 'R' && c2 == 'o'){
            int v = va_arg(*args, int);
            st = to_roman(v, &piece);
        }else if(c1 == 'Z' && c2 == 'r'){
            unsigned int v = va_arg(*args, unsigned int);
            st = to_zeckendorf(v, &piece);
        }else if(c1 == 'C' && (c2 == 'v' || c2 == 'V')){
            int v = va_arg(*args, int);
            int base = va_arg(*args, int);
            st = num_to_base(v, base, c2 == 'V', &piece);
        }else if((c1 == 't' && c2 == 'o') || (c1 == 'T' && c2 == 'O')){
            const char *s = va_arg(*args, const char *);
            int base = va_arg(*args, int);
            long long v = 0;
            if(c1 == 't'){
                st = to_ten_low(s, base, &v);
            }else{
                st = to_ten_high(s, base, &v);
            }
            if(st == STATUS_OK){
                st = num_to_base(v, 10, 0, &piece);
            }
        }else if(c1 == 'm' && c2 == 'i'){
            int v = va_arg(*args, int);
            st = dump_bytes(&v, sizeof(v), &piece);
        }else if(c1 == 'm' && c2 == 'u'){
            unsigned int v = va_arg(*args, unsigned int);
            st = dump_bytes(&v, sizeof(v), &piece);
        }else if(c1 == 'm' && c2 == 'd'){
            double v = va_arg(*args, double);
            st = dump_bytes(&v, sizeof(v), &piece);
        }else if(c1 == 'm' && c2 == 'f'){
            float v = (float)va_arg(*args, double);
            st = dump_bytes(&v, sizeof(v), &piece);
        }else{
            st = STATUS_ERROR_VALUE;
        }

        if(st == STATUS_OK){
            st = out_piece(&out, piece);
        }
        i += 3;
    }

    if(st != STATUS_OK){
        free(out);
        return st;
    }
    size_t n = 0;
    st = str_len(out, &n);
    if(st != STATUS_OK){
        free(out);
        return st;
    }
    *result = out;
    *len = n;
    return STATUS_OK;
}

int overfprintf(FILE *stream, const char *format, ...){
    if(stream == NULL || format == NULL){
        return -1;
    }
    va_list args;
    va_start(args, format);
    char *res = NULL;
    size_t len = 0;
    Status st = format_all(format, &args, &res, &len);
    va_end(args);
    if(st != STATUS_OK){
        return -1;
    }
    if(len > (size_t)INT_MAX){
        free(res);
        return -1;
    }
    size_t written = fwrite(res, 1, len, stream);
    free(res);
    return (written == len) ? (int)len : -1;
}

// как sprintf: размер буфера не передаётся, буфер должен быть достаточным
int oversprintf(char *buf, const char *format, ...){
    if(buf == NULL || format == NULL){
        return -1;
    }
    va_list args;
    va_start(args, format);
    char *res = NULL;
    size_t len = 0;
    Status st = format_all(format, &args, &res, &len);
    va_end(args);
    if(st != STATUS_OK){
        return -1;
    }
    if(len > (size_t)INT_MAX){
        free(res);
        return -1;
    }
    for(size_t i = 0; i <= len; i++){
        buf[i] = res[i];
    }
    free(res);
    return (int)len;
}

int main(void){
    int n;
    n = overfprintf(stdout, "%Ro %Zr\n", 1994, 10u);               // MCMXCIV 010011
    if(n < 0){ fprintf(stderr, "Ошибка в %%Ro/%%Zr\n"); }
    n = overfprintf(stdout, "%Cv %CV %Cv\n", 255, 16, 255, 16, -255, 2);
    if(n < 0){ fprintf(stderr, "Ошибка в %%Cv/%%CV\n"); }          // ff FF -11111111
    n = overfprintf(stdout, "%to %TO\n", "1a3", 16, "1A3", 16);    // 419 419
    if(n < 0){ fprintf(stderr, "Ошибка в %%to/%%TO\n"); }
    n = overfprintf(stdout, "%mi\n%mu\n", 1, 256u);                // дампы int и unsigned
    if(n < 0){ fprintf(stderr, "Ошибка в %%mi/%%mu\n"); }
    n = overfprintf(stdout, "%mf\n%md\n", 1.0f, 1.0);              // дампы float и double
    if(n < 0){ fprintf(stderr, "Ошибка в %%mf/%%md\n"); }
    n = overfprintf(stdout, "%d %c %s 100%%\n", 42, 'x', "abc");   // 42 x abc 100%
    if(n < 0){ fprintf(stderr, "Ошибка в стандартных спецификаторах\n"); }

    char buf[256];
    n = oversprintf(buf, "%Ro и %Cv", 14, -255, 16);
    if(n >= 0){
        printf("%s (%d)\n", buf, n);                               // XIV и -ff (8)
    }else{
        fprintf(stderr, "Ошибка в oversprintf\n");
    }

    n = overfprintf(stdout, "%Ro\n", 0);                           // ошибка: у 0 нет римской записи
    if(n < 0){
        fprintf(stderr, "Ожидаемая ошибка: некорректное значение\n");
    }
    return 0;
}