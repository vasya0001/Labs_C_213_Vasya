
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

typedef enum {
    STATUS_OK = 0,
    STATUS_INVALID_ARG,
    STATUS_MEMORY_ERROR,
    STATUS_ERROR_NULL
} Status;

typedef struct DigitNode {
    char symbol;
    struct DigitNode *next;
} DigitNode;

//Сложение 
unsigned int bit_add(unsigned int a, unsigned int b) {
    while (b != 0U) {
        unsigned int carry = (a & b) << 1;
        a = a ^ b;
        b = carry;
    }
    return a;
}

//Вычитание только битовыми операциями
unsigned int bit_sub(unsigned int a, unsigned int b) {
    return bit_add(a, bit_add(~b, 1U));
}

// Получение символа по значению цифры
char digit_to_char(unsigned int digit) {
    switch (digit) {
        case 0U: return '0';
        case 1U: return '1';
        case 2U: return '2';
        case 3U: return '3';
        case 4U: return '4';
        case 5U: return '5';
        case 6U: return '6';
        case 7U: return '7';
        case 8U: return '8';
        case 9U: return '9';
        case 10U: return 'A';
        case 11U: return 'B';
        case 12U: return 'C';
        case 13U: return 'D';
        case 14U: return 'E';
        case 15U: return 'F';
        case 16U: return 'G';
        case 17U: return 'H';
        case 18U: return 'I';
        case 19U: return 'J';
        case 20U: return 'K';
        case 21U: return 'L';
        case 22U: return 'M';
        case 23U: return 'N';
        case 24U: return 'O';
        case 25U: return 'P';
        case 26U: return 'Q';
        case 27U: return 'R';
        case 28U: return 'S';
        case 29U: return 'T';
        case 30U: return 'U';
        case 31U: return 'V';
        default: return '?';
    }
}

//Освобождение списка 
void free_nodes(DigitNode *head) {
    while (head != NULL) {
        DigitNode *temp = head;
        head = head->next;
        free(temp);
    }
}

// Перевод числа в систему с основанием 2**r
Status convert_to_base_2r(
    const int num,
    const int r,
    DigitNode **result
) {
    if (result == NULL) {
        return STATUS_ERROR_NULL;
    }

    *result = NULL;

    if (r < 1 || r > 5) {
        return STATUS_INVALID_ARG;
    }

    unsigned int u_num = (unsigned int)num;
    int is_negative = 0;

    if (num < 0) {
        is_negative = 1;
        u_num = bit_sub(0U, u_num);
    }

    const unsigned int mask = ~(~0U << (unsigned int)r);

    if (u_num == 0U) {
        DigitNode *node = (DigitNode *)malloc(sizeof(DigitNode));

        if (node == NULL) {
            return STATUS_MEMORY_ERROR;
        }

        node->symbol = '0';
        node->next = NULL;
        *result = node;
    } else {
        while (u_num != 0U) {
            unsigned int digit = u_num & mask;

            DigitNode *node = (DigitNode *)malloc(sizeof(DigitNode));

            if (node == NULL) {
                free_nodes(*result);
                *result = NULL;
                return STATUS_MEMORY_ERROR;
            }

            node->symbol = digit_to_char(digit);
            node->next = *result;
            *result = node;

            u_num >>= (unsigned int)r;
        }
    }

    if (is_negative != 0) {
        DigitNode *node = (DigitNode *)malloc(sizeof(DigitNode));

        if (node == NULL) {
            free_nodes(*result);
            *result = NULL;
            return STATUS_MEMORY_ERROR;
        }

        node->symbol = '-';
        node->next = *result;
        *result = node;
    }

    return STATUS_OK;
}

//Вывод
void print_conversion(const int number, const int r) {
    DigitNode *converted = NULL;

    Status st = convert_to_base_2r(number, r, &converted);

    switch (st) {
        case STATUS_OK: {
            printf("Число: %11d | r = %d | основание %u -> ",
                   number, r, 1U << (unsigned int)r);

            DigitNode *current = converted;

            while (current != NULL) {
                putchar(current->symbol);
                current = current->next;
            }

            putchar('\n');

            free_nodes(converted);
            break;
        }

        case STATUS_INVALID_ARG:
            fprintf(stderr, "Ошибка: некорректное основание\n");
            break;

        case STATUS_MEMORY_ERROR:
            fprintf(stderr, "Ошибка выделения памяти\n");
            break;

        case STATUS_ERROR_NULL:
            fprintf(stderr, "Ошибка нулевого указателя\n");
            break;

        default:
            fprintf(stderr, "Неизвестная ошибка\n");
            break;
    }
}

int main(void) {
    print_conversion(0, 1);
    print_conversion(42, 1);
    print_conversion((int)bit_sub(0U, 42U), 1);

    print_conversion(255, 2);
    print_conversion(1024, 3);

    print_conversion(INT_MAX, 4);
    print_conversion(INT_MIN, 5);

    printf("\n");

    return 0;
}
