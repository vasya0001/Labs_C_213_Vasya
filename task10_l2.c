#include <float.h>
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum {
    STATUS_OK = 0,
    STATUS_INVALID_ARG,
    STATUS_ALLOC_ERROR
} Status;

static bool is_valid_double(const double x) {
    return isfinite(x) != 0 && fabs(x) <= DBL_MAX;
}

static Status parse_eps_arg(const char *const str, double *const out_eps) {
    if (str == NULL || out_eps == NULL || str[0] == '\0') {
        return STATUS_INVALID_ARG;
    }

    char *end_ptr = NULL;
    const double val = strtod(str, &end_ptr);
    if (end_ptr == str || *end_ptr != '\0' || !is_valid_double(val) || val <= 0.0) {
        return STATUS_INVALID_ARG;
    }

    *out_eps = val;
    return STATUS_OK;
}

Status shift_polynomial(
    const double eps,
    const double a,
    double **const out_coeffs,
    const int degree,
    ...
) {
    if (!is_valid_double(eps) || eps <= 0.0 || !is_valid_double(a) ||
        out_coeffs == NULL || degree < 0) {
        return STATUS_INVALID_ARG;
    }

    const size_t count = (size_t)degree + 1U;
    double *const coeffs = malloc(count * sizeof(*coeffs));
    if (coeffs == NULL) {
        return STATUS_ALLOC_ERROR;
    }

    va_list args;
    va_start(args, degree);
    for (size_t i = 0; i < count; ++i) {
        const double val = va_arg(args, double);
        if (!is_valid_double(val)) {
            va_end(args);
            free(coeffs);
            return STATUS_INVALID_ARG;
        }
        coeffs[i] = val;
    }
    va_end(args);

    if (fabs(a) >= eps) {
        for (size_t k = 0; k < count; ++k) {
            for (size_t j = count - 1U; j > k; --j) {
                coeffs[j - 1U] += coeffs[j] * a;
                if (!is_valid_double(coeffs[j - 1U])) {
                    free(coeffs);
                    return STATUS_ALLOC_ERROR;
                }
            }
        }
    }

    for (size_t i = 0; i < count; ++i) {
        if (fabs(coeffs[i]) < eps) {
            coeffs[i] = 0.0;
        }
    }

    *out_coeffs = coeffs;
    return STATUS_OK;
}

static void print_polynomial(
    const double *const coeffs,
    const int degree,
    const double shift_a,
    const bool is_shifted
) {
    if (coeffs == NULL || degree < 0) {
        return;
    }

    for (int i = 0; i <= degree; ++i) {
        const double c = coeffs[i];
        if (i == 0) {
            printf("%.4g", c);
        } else {
            printf(" %c %.4g", (c < 0.0) ? '-' : '+', fabs(c));
        }

        if (i >= 1) {
            if (is_shifted) {
                if (shift_a < 0.0) {
                    printf("*(x + %.4g)", fabs(shift_a));
                } else {
                    printf("*(x - %.4g)", shift_a);
                }
            } else {
                printf("*x");
            }

            if (i > 1) {
                printf("^%d", i);
            }
        }
    }
    printf("\n");
}

static void print_status(const Status st, const char *const label) {
    switch (st) {
        case STATUS_OK:
            printf("%s: OK\n", label);
            break;
        case STATUS_INVALID_ARG:
            printf("%s: некорректный аргумент\n", label);
            break;
        case STATUS_ALLOC_ERROR:
            printf("%s: ошибка выделения памяти или переполнения\n", label);
            break;
        default:
            printf("%s: неизвестный статус (%d)\n", label, (int)st);
            break;
    }
}

int main(const int argc, char *const argv[]) {
    if (argc != 2) {
        printf("Использование: %s <eps>\n", (argc > 0 && argv[0] != NULL) ? argv[0] : "program");
        return 1;
    }

    double eps = 0.0;
    const Status eps_status = parse_eps_arg(argv[1], &eps);
    if (eps_status != STATUS_OK) {
        print_status(eps_status, "Разбор eps");
        return 1;
    }

    /* Тест 1: f(x) = 1 + 2x + 3x^2, a = 1 */
    const double f1[] = {1.0, 2.0, 3.0};
    const int deg1 = 2;
    const double a1 = 1.0;
    double *g1 = NULL;
    const Status st1 = shift_polynomial(eps, a1, &g1, deg1, f1[0], f1[1], f1[2]);
    print_status(st1, "Тест 1");
    if (st1 == STATUS_OK && g1 != NULL) {
        printf("  Исходный f(x) = ");
        print_polynomial(f1, deg1, 0.0, false);
        printf("  Итоговый g(x) = ");
        print_polynomial(g1, deg1, a1, true);
        free(g1);
    }

    /* Тест 2: степень 0, f(x) = 5, a = 10 */
    const double f2[] = {5.0};
    const int deg2 = 0;
    const double a2 = 10.0;
    double *g2 = NULL;
    const Status st2 = shift_polynomial(eps, a2, &g2, deg2, f2[0]);
    print_status(st2, "Тест 2");
    if (st2 == STATUS_OK && g2 != NULL) {
        printf("  Исходный f(x) = ");
        print_polynomial(f2, deg2, 0.0, false);
        printf("  Итоговый g(x) = ");
        print_polynomial(g2, deg2, a2, true);
        free(g2);
    }

    /* Тест 3: отрицательные коэффициенты и сдвиг a = -2 */
    const double f3[] = {4.0, -3.0, 0.0, 1.0};
    const int deg3 = 3;
    const double a3 = -2.0;
    double *g3 = NULL;
    const Status st3 = shift_polynomial(eps, a3, &g3, deg3, f3[0], f3[1], f3[2], f3[3]);
    print_status(st3, "Тест 3");
    if (st3 == STATUS_OK && g3 != NULL) {
        printf("  Исходный f(x) = ");
        print_polynomial(f3, deg3, 0.0, false);
        printf("  Итоговый g(x) = ");
        print_polynomial(g3, deg3, a3, true);
        free(g3);
    }

    /* Тест 4: некорректная степень */
    double *g4 = NULL;
    const Status st4 = shift_polynomial(eps, 1.0, &g4, -1);
    print_status(st4, "Тест 4");

    return 0;
}