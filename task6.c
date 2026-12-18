#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include <string.h>

#define MAX_SPEC 64

/* Источник данных - фпйл или строка */
typedef struct{
    FILE *file;
    const char *str;
    size_t pos;
} Source;

/* Результат чтения одного нестандартного флага */
typedef enum{
    CONV_OK,        /* число прочитано */
    CONV_NO_MATCH,  /* нет подходящих символов */
    CONV_EOF,       /* вход закончился */
    CONV_BAD_ARG    /* неверные аргументы */
}ConvStatus;

/* Читает один символ из источника - EOF, если данные закончились */
static int src_get(Source *src){
    if(src == NULL){
        return EOF;
    }
    int c = EOF;
    if(src->file != NULL){
        c = fgetc(src->file);
    }
    else if(src->str != NULL){
        unsigned char u = (unsigned char)src->str[src->pos];
        if(u != '\0'){
            c = u;
        }
    }
    if(c != EOF){
        src->pos++;
    }
    return c;
}

/* Возвращает последний прочитанный символ обратно в источник*/
static void src_unget(Source *src, int c){
    if(src == NULL || c == EOF){
        return;
    }
    if(src->file != NULL){
        ungetc(c, src->file);
    }
    src->pos--;
}

/* Пропускает пробельные символы во входных данных*/
static void skip_spaces(Source *src){
    int c = src_get(src);
    while(c != EOF && isspace(c)){
        c = src_get(src);
    }
    src_unget(src, c);
}

/* Значение одной римской цифры, 0 - если символ не римская цифра. */
static int roman_value(int c){
    switch(toupper(c)){
        case 'I': return 1;
        case 'V': return 5;
        case 'X': return 10;
        case 'L': return 50;
        case 'C': return 100;
        case 'D': return 500;
        case 'M': return 1000;
        default: return 0;
    }
}

/* %Ro - читает римское число*/
static ConvStatus read_roman(Source *src, int *result){
    if(src == NULL || result == NULL){
        return CONV_BAD_ARG;
    }
    skip_spaces(src);
    int total = 0;
    int prev = 0;
    size_t digits = 0;
    int c = src_get(src);
    while(c != EOF){
        int v = roman_value(c);
        if(v == 0){
            src_unget(src, c);
            break;
        }
        if(prev < v){
            total += v - 2 * prev;
        }
        else{
            total += v;
        }
        prev = v;
        digits++;
        c = src_get(src);
    }
    if(digits == 0){
        return (c == EOF) ? CONV_EOF : CONV_NO_MATCH;
    }
    *result = total;
    return CONV_OK;
}

/* %Zr - читает число в цекендорфовом представлении */
static ConvStatus read_zeckendorf(Source *src, unsigned int *result){
    if(src == NULL || result == NULL){
        return CONV_BAD_ARG;
    }
    skip_spaces(src);
    unsigned int fib_cur = 1;
    unsigned int fib_next = 2;
    unsigned int total = 0;
    int prev_one = 0;
    size_t count = 0;
    int c = src_get(src);
    while(c != EOF){
        if(c != '0' && c != '1'){
            src_unget(src, c);
            break;
        }
        count++;
        if(c == '1'){
            if(prev_one){
                break;  /* это завершающая единица, она уже прочитана */
            }
            total += fib_cur;
            prev_one = 1;
        }
        else{
            prev_one = 0;
        }
        unsigned int tmp = fib_cur + fib_next;
        fib_cur = fib_next;
        fib_next = tmp;
        c = src_get(src);
    }
    if(count == 0){
        return (c == EOF) ? CONV_EOF : CONV_NO_MATCH;
    }
    *result = total;
    return CONV_OK;
}

/* Значение символа-цифры: 0-9, а буквы - только нужного регистра
 */
static int digit_value(int c, int upper){
    if(c >= '0' && c <= '9'){
        return c - '0';
    }
    if(!upper && c >= 'a' && c <= 'z'){
        return c - 'a' + 10;
    }
    if(upper && c >= 'A' && c <= 'Z'){
        return c - 'A' + 10;
    }
    return -1;
}

/* %Cv / %CV: читает целое число в системе счисления base 2-36(или 10)
   */
static ConvStatus read_base(Source *src, int base, int upper, int *result){
    if(src == NULL || result == NULL){
        return CONV_BAD_ARG;
    }
    if(base < 2 || base > 36){
        base = 10;
    }
    skip_spaces(src);
    int sign = 1;
    int c = src_get(src);
    if(c == '-'){
        sign = -1;
        c = src_get(src);
    }
    else if(c == '+'){
        c = src_get(src);
    }
    int total = 0;
    size_t digits = 0;
    while(c != EOF){
        int d = digit_value(c, upper);
        if(d < 0 || d >= base){
            src_unget(src, c);
            break;
        }
        total = total * base + d;
        digits++;
        c = src_get(src);
    }
    if(digits == 0){
        return (c == EOF) ? CONV_EOF : CONV_NO_MATCH;
    }
    *result = sign * total;
    return CONV_OK;
}

/* Общая часть обеих функций. Идет по формату:
   - пробел в формате пропускает пробелы во входе;
   - обычный символ должен совпасть с символом входа;
   - %Ro, %Zr, %Cv, %CV обрабатываем сами;
   - все остальные флаги (%d, %s, %5lf, %*d, %[a-z], %c, %%) выделяем из формата
     вместе с модификаторами и отдаем настоящим fscanf/sscanf (с добавкой %n,
     чтобы узнать, сколько символов они прочитали).
   Возвращает, как и scanf: число присвоенных значений или EOF, если вход закончился
   до первого присваивания. */
static int over_scan(Source *src, const char *format, va_list args){
    int assigned = 0;
    int input_failure = 0;
    int stop = 0;
    size_t i = 0;
    while(format[i] != '\0' && !stop){
        if(isspace((unsigned char)format[i])){
            skip_spaces(src);
            i++;
            continue;
        }
        if(format[i] != '%'){
            int c = src_get(src);
            if(c != (unsigned char)format[i]){
                if(c == EOF){
                    input_failure = 1;
                }
                src_unget(src, c);
                stop = 1;
            }
            i++;
            continue;
        }
        /*наши флаги*/
        int custom = 1;
        ConvStatus st = CONV_BAD_ARG;
        if(format[i + 1] == 'R' && format[i + 2] == 'o'){
            int *target = va_arg(args, int *);
            int value = 0;
            st = read_roman(src, &value);
            if(st == CONV_OK){
                if(target == NULL){
                    st = CONV_BAD_ARG;
                }
                else{
                    *target = value;
                }
            }
            i += 3;
        }
        else if(format[i + 1] == 'Z' && format[i + 2] == 'r'){
            unsigned int *target = va_arg(args, unsigned int *);
            unsigned int value = 0;
            st = read_zeckendorf(src, &value);
            if(st == CONV_OK){
                if(target == NULL){
                    st = CONV_BAD_ARG;
                }
                else{
                    *target = value;
                }
            }
            i += 3;
        }
        else if(format[i + 1] == 'C' && (format[i + 2] == 'v' || format[i + 2] == 'V')){
            int upper = (format[i + 2] == 'V');
            int *target = va_arg(args, int *);
            int base = va_arg(args, int);
            int value = 0;
            st = read_base(src, base, upper, &value);
            if(st == CONV_OK){
                if(target == NULL){
                    st = CONV_BAD_ARG;
                }
                else{
                    *target = value;
                }
            }
            i += 3;
        }
        else{
            custom = 0;
        }
        if(custom){
            if(st == CONV_OK){
                assigned++;
            }
            else{
                stop = 1;
                if(st == CONV_EOF){
                    input_failure = 1;
                }
            }
            continue;
        }
        /*стандартные флаги - собираем строку-спецификацию*/
        char spec[MAX_SPEC];
        size_t len = 0;
        spec[len++] = '%';
        i++;
        int suppress = 0;
        if(format[i] == '*'){
            suppress = 1;
            spec[len++] = '*';
            i++;
        }
        while(isdigit((unsigned char)format[i]) && len < MAX_SPEC - 8){
            spec[len++] = format[i++];
        }
        while(format[i] != '\0' && strchr("hlLjzt", format[i]) != NULL && len < MAX_SPEC - 8){
            spec[len++] = format[i++];
        }
        char conv = format[i];
        if(conv == '\0'){
            stop = 1;
            continue;
        }
        spec[len++] = conv;
        i++;
        if(conv == '['){
            if(format[i] == '^'){
                spec[len++] = format[i++];
            }
            if(format[i] == ']'){
                spec[len++] = format[i++];
            }
            while(format[i] != '\0' && format[i] != ']' && len < MAX_SPEC - 8){
                spec[len++] = format[i++];
            }
            if(format[i] != ']'){
                stop = 1;   /* слишком длинная или незакрытая спецификация */
                continue;
            }
            spec[len++] = format[i++];
        }
        if(conv == 'n'){
            /* %n - сколько символов прочитано*/
            if(!suppress){
                int *target = va_arg(args, int *);
                if(target != NULL){
                    *target = (int)src->pos;
                }
            }
            continue;
        }
        spec[len++] = '%';
        spec[len++] = 'n';
        spec[len] = '\0';
        int needs_ptr = (!suppress && conv != '%');
        int consumed = -1;
        int r = 0;
        if(needs_ptr){
            void *ptr = va_arg(args, void *);
            if(src->file != NULL){
                r = fscanf(src->file, spec, ptr, &consumed);
            }
            else{
                r = sscanf(src->str + src->pos, spec, ptr, &consumed);
            }
        }
        else{
            if(src->file != NULL){
                r = fscanf(src->file, spec, &consumed);
            }
            else{
                r = sscanf(src->str + src->pos, spec, &consumed);
            }
        }
        if(consumed >= 0){
            src->pos += (size_t)consumed;
            if(needs_ptr){
                assigned++;
            }
        }
        else{
            if(r == EOF){
                input_failure = 1;
            }
            stop = 1;
        }
    }
    if(input_failure && assigned == 0){
        return EOF;
    }
    return assigned;
}

/* Аналог fscanf - читает из файла*/
int overfscanf(FILE *stream, const char *format, ...){
    if(stream == NULL || format == NULL){
        return EOF;
    }
    Source src = {stream, NULL, 0};
    va_list args;
    va_start(args, format);
    int result = over_scan(&src, format, args);
    va_end(args);
    return result;
}

/* Аналог sscanf - читает из строки */
int oversscanf(const char *str, const char *format, ...){
    if(str == NULL || format == NULL){
        return EOF;
    }
    Source src = {NULL, str, 0};
    va_list args;
    va_start(args, format);
    int result = over_scan(&src, format, args);
    va_end(args);
    return result;
}

int main(void){
    int a = 0;
    int b = 0;
    unsigned int z = 0;
    char ch = 0;
    char name[16] = "";
    int r = 0;

    /* %Ro */
    r = oversscanf("XLII", "%Ro", &a);
    printf("%%Ro  \"XLII\" -> %d\n", a);

    /* %Zr: 100 = 89 + 8 + 3 */
    r = oversscanf("00101000011", "%Zr", &z);
    printf("%%Zr  \"00101000011\" -> %u,\n", z);

    /* %Cv и %CV: основание передается вторым параметром */
    r = oversscanf("ff", "%Cv", &a, 16);
    printf("%%Cv  \"ff\" base 16  -> %d\n", a);
    r = oversscanf("FF", "%CV", &a, 16);
    printf("%%CV  \"FF\" base 16  -> %d\n", a);
    r = oversscanf("-1010", "%Cv", &a, 2);
    printf("%%Cv  \"-1010\" base 2 -> %d\n", a);
    r = oversscanf("123", "%Cv", &a, 99);
    printf("%%Cv  \"123\" base 99 -> %d основание не 2-36, будет в десятичной\n", a);

    /* смесь стандартных и новых флагов в одной строке формата */
    int c36 = 0;
    r = oversscanf("25 XIV 1011 zz bob", "%d %Ro %Zr %Cv %15s", &a, &b, &z, &c36, 36, name);
    printf("вместе %d, %d (14), %u (4), %d (1295), %s\n", a, b, z, c36, name);

    /* стандартные флаги: %*d пропускает число, %c читает символ */
    r = oversscanf("10 20 x", "%2d %*d %c", &a, &ch);
    printf("стандартные - a=%d ch=%c\n", a, ch);

    /* конец входа до первого присваивания -> EOF */
    r = oversscanf("", "%Ro", &a);
    printf("пустой вход - вернула %d (EOF = %d)\n", r, EOF);

    /* overfscanf: читаем из временного файла */
    FILE *f = tmpfile();
    if(f == NULL){
        fprintf(stderr, "Ошибка: не удалось создать временный файл\n");
        return 1;
    }
    if(fputs("MCMXCIV 00101000011 7f\n", f) == EOF){
        fprintf(stderr, "Ошибка записи во временный файл\n");
        fclose(f);
        return 1;
    }
    rewind(f);
    r = overfscanf(f, "%Ro %Zr %Cv", &a, &z, &b, 16);
    printf("файл: Ro=%d (1994), Zr=%u (100), Cv=%d (127), вернула %d\n", a, z, b, r);
    fclose(f);
    return 0;
}