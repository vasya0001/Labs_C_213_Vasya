#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>

typedef enum {
    STATUS_OK = 0,
    STATUS_INVALID_ARG,
    STATUS_MEMORY_ERROR,
    STATUS_ERROR_FILE,
    STATUS_ERROR_NULL,
    STATUS_ERROR_OVERFLOW
} Status;

unsigned int bit_add(unsigned int a, unsigned int b) {
    while (b != 0) {
        unsigned int carry = (a & b) << 1;
        a = a ^ b;
        b = carry;
    }
    return a;
}

unsigned int bit_sub(unsigned int a, unsigned int b) {
    return bit_add(a, bit_add(~b, 1U));
}

Status convert_to_base_2r(const int num, const int r, char **result_str) {
    if (result_str == NULL || r < 1 || r > 5) {
        return STATUS_INVALID_ARG;
    }

    const char alphabet[] = "0123456789ABCDEFGHIJKLMNOPQRSTUV";
    
    bool is_negative = false;
    unsigned int u_num = 0;

    if (num < 0) {
        is_negative = true;
        u_num = bit_add(~((unsigned int)num), 1U);
    } else {
        u_num = (unsigned int)num;
    }

    // Максимальная длина строки: 32 бита (при r = 1) + знак '-' + '\0' = 34 байта
    const size_t max_len = bit_add(sizeof(unsigned int) << 3, 2U);
    char *buffer = (char *)malloc(max_len);
    if (buffer == NULL) {
        return STATUS_MEMORY_ERROR;
    }

    // Маска из r единиц: (1 << r) - 1
    const unsigned int mask = bit_sub(1U << r, 1U);
    size_t idx = 0;

    // Особый случай: ноль
    if (u_num == 0) {
        buffer[idx] = '0';
        idx = bit_add(idx, 1U);
    } else {
        while (u_num > 0) {
            unsigned int digit = u_num & mask;
            buffer[idx] = alphabet[digit];
            idx = bit_add(idx, 1U);
            u_num >>= r;
        }
    }

    if (is_negative) {
        buffer[idx] = '-';
        idx = bit_add(idx, 1U);
    }

    buffer[idx] = '\0';

    // Разворот полученной строки на месте
    size_t left = 0;
    size_t right = bit_sub(idx, 1U);
    while (left < right) {
        char temp = buffer[left];
        buffer[left] = buffer[right];
        buffer[right] = temp;

        left = bit_add(left, 1U);
        right = bit_sub(right, 1U);
    }

    *result_str = buffer;
    return STATUS_OK;
}

// Демонстрация работы (разделение логики и ввода/вывода)
void print_conversion(const int number, const int r) {
    char *converted = NULL;
    Status st = convert_to_base_2r(number, r, &converted);

    switch (st) {
        case STATUS_OK:
            printf("Число: %11d | r = %d (основание %2d) -> %s\n",
                   number, r, (1 << r), converted);
            free(converted);
            break;
        case STATUS_INVALID_ARG:
            fprintf(stderr, "Ошибка: некорректные аргументы (r = %d).\n", r);
            break;
        case STATUS_MEMORY_ERROR:
            fprintf(stderr, "Ошибка: не удалось выделить память.\n");
            break;
    }
}
int main(void) {
    const int test_numbers[] = {0, 42, -42, 255, 1024, INT_MAX, INT_MIN};
    const size_t count = sizeof(test_numbers) / sizeof(test_numbers[0]);

    for (size_t i = 0; i < count; i = bit_add(i, 1U)) {
        for (int r = 1; r <= 5; r = (int)bit_add((unsigned int)r, 1U)) {
            print_conversion(test_numbers[i], r);
        }
        printf("\n");
    }

    print_conversion(100, 6);
    return 0;
}
