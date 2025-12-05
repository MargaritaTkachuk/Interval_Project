/* Interval_test.c
 * Тестовий файл для модуля Interval (C)
 * При запуску пропонується вибрати режим: console / file
 */

#include "Interval.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>

// --- Хелпер для друку значка (потрібен для коректного виводу типу) ---
const char* get_ineq_symbol_c(IneqType type) {
    switch (type) {
        case GT: return ">";
        case LT: return "<";
        case GE: return ">=";
        case LE: return "<=";
        case EQ: return "=";
        case NE: return "!=";
    }
    return "?";
}

// --- Функція для читання нерівності з консолі (С-версія) ---
void read_ineq_console_c(QuadraticIneq *q) {
    printf("\n--- Введення квадратної нерівності ax^2 + bx + c (type) 0 ---\n");
    printf("Введіть коефіцієнти a, b, c: ");
    if (scanf("%lf %lf %lf", &q->a, &q->b, &q->c) != 3) {
        printf("Помилка вводу коефіцієнтів. Використовуємо a=1, b=0, c=-4\n");
        q->a = 1; q->b = 0; q->c = -4;
        // Очищення буфера вводу для C
        int c; while ((c = getchar()) != '\n' && c != EOF);
    }

    int type_val;
    printf("Введіть тип нерівності (0:GT >, 1:LT <, 2:GE >=, 3:LE <=, 4:EQ =, 5:NE != ): ");
    if (scanf("%d", &type_val) != 1 || type_val < 0 || type_val > 5) {
        printf("Некоректний тип. Використовуємо GT (0).\n");
        type_val = 0;
        // Очищення буфера вводу для C
        int c; while ((c = getchar()) != '\n' && c != EOF);
    }
    q->type = (IneqType)type_val;
}

// --- Функція тестування нерівності з файлу (С-версія) ---
bool test_ineq_from_file_c(const char* fname, FILE *out) {
    FILE *f = fopen(fname, "r");
    if (!f) {
        fprintf(stderr, "Не вдалося відкрити %s\n", fname);
        return false;
    }

    size_t count;
    if (fscanf(f, "%zu", &count) != 1) {
        fprintf(stderr, "Помилка читання кількості нерівностей.\n");
        fclose(f); return false;
    }

    printf("Читання %zu нерівностей з файлу %s...\n", count, fname);
    fprintf(out, "--- Результати розв'язання нерівностей з файлу ---\n");

    for (size_t i = 0; i < count; ++i) {
        QuadraticIneq q;
        int type_val;

        if (fscanf(f, "%lf %lf %lf %d", &q.a, &q.b, &q.c, &type_val) != 4) {
            fprintf(stderr, "Помилка читання нерівності #%zu\n", i + 1);
            break;
        }

        if (type_val >= 0 && type_val <= 5) {
            q.type = (IneqType)type_val;
            SetIntervals solution = solve_quadratic_ineq(&q);
            const char* symbol = get_ineq_symbol_c(q.type);

            // Вивід
            printf("[%zu] %gx^2 + %gx + %g %s 0\n", i+1, q.a, q.b, q.c, symbol);
            printf("  Розв'язок: "); set_print(&solution, stdout);
            printf("  Довжина: %g\n", set_length(&solution));

            fprintf(out, "[%zu] %gx^2 + %gx + %g %s 0\n", i+1, q.a, q.b, q.c, symbol);
            fprintf(out, "  Розв'язок: "); set_print(&solution, out);
            fprintf(out, "  Довжина: %g\n", set_length(&solution));

            set_free(&solution);
        } else {
            fprintf(stderr, "Некоректний тип нерівності (%d) для #%zu. Пропускаємо.\n", type_val, i + 1);
        }
    }

    fclose(f);
    return true;
}

// --- MAIN ---
int main(int argc, char **argv) {
    printf("Interval C test harness\n");
    printf("Виберіть режим тесту:\n1 - SetIntervals (console)\n2 - SetIntervals (file Interval_test.dat)\n3 - QuadraticIneq (console)\n4 - QuadraticIneq (file Quadratic_test.dat)\n> ");
    int mode = 0;

    if (scanf("%d", &mode) != 1) mode = 1;

    FILE *out = fopen("Interval_result.txt", "w");
    if (!out) out = stdout;

    // --- РЕЖИМ 3: Тестування нерівності з консолі ---
    if (mode == 3) {
        QuadraticIneq q;
        read_ineq_console_c(&q);

        SetIntervals solution = solve_quadratic_ineq(&q);
        const char* symbol = get_ineq_symbol_c(q.type);

        printf("\n--- Результат розв'язання ---\n");
        printf("Нерівність: %gx^2 + %gx + %g %s 0\n", q.a, q.b, q.c, symbol);
        printf("Розв'язок: "); set_print(&solution, stdout);
        printf("Довжина розв'язку: %g\n", set_length(&solution));

        fprintf(out, "Нерівність: %gx^2 + %gx + %g %s 0\n", q.a, q.b, q.c, symbol);
        fprintf(out, "Розв'язок: "); set_print(&solution, out);
        fprintf(out, "Довжина розв'язку: %g\n", set_length(&solution));

        if (out != stdout) fclose(out);
        set_free(&solution);
        return 0;
    }

    // --- РЕЖИМ 4: Тестування нерівностей з файлу ---
    if (mode == 4) {
        if (!test_ineq_from_file_c("Quadratic_test.dat", out)) {
            if (out != stdout) fclose(out);
            return 1;
        }
        if (out != stdout) fclose(out);
        return 0;
    }

    // --- РЕЖИМИ 1 та 2: Операції над множинами (Оригінальний код) ---
    SetIntervals S1; set_init(&S1);
    SetIntervals S2; set_init(&S2);

    if (mode == 1) {
        printf("Введіть кількість інтервалів для множини A: ");
        size_t n; if (scanf("%zu", &n) != 1) n = 0;
        for (size_t i=0;i<n;++i) {
            Interval I; interval_read_console(&I);
            set_add_interval(&S1, I);
        }
        printf("Введіть кількість інтервалів для множини B: ");
        if (scanf("%zu", &n) != 1) n = 0;
        for (size_t i=0;i<n;++i) {
            Interval I; interval_read_console(&I);
            set_add_interval(&S2, I);
        }
    } else { /* mode == 2 */
        if (!load_intervals_from_file(&S1, "Interval_test.dat")) {
            printf("Не вдалося відкрити Interval_test.dat\n");
            if (out != stdout) fclose(out);
            return 1;
        }
        /* Примітка: Оскільки load_intervals_from_file читає лише один набір,
           S2 залишиться порожнім або S1 буде містити всі дані, що не є типовим
           для операцій A U B, A ∩ B. Для коректного тестування SetIntervals
           потрібна розширена логіка читання у load_intervals_from_file. */
    }

    SetIntervals U = set_union(&S1, &S2);
    SetIntervals I = set_intersection(&S1, &S2);
    SetIntervals D = set_difference(&S1, &S2);

    printf("A = "); set_print(&S1, stdout);
    printf("B = "); set_print(&S2, stdout);
    printf("A U B = "); set_print(&U, stdout);
    printf("A ∩ B = "); set_print(&I, stdout);
    printf("A \\ B = "); set_print(&D, stdout);
    printf("Lengths: |A|=%g |B|=%g |AUB|=%g\n", set_length(&S1), set_length(&S2), set_length(&U));

    fprintf(out, "--- Результати операцій над множинами ---\n");
    fprintf(out, "A = "); set_print(&S1, out);
    fprintf(out, "B = "); set_print(&S2, out);
    fprintf(out, "A U B = "); set_print(&U, out);
    fprintf(out, "A ∩ B = "); set_print(&I, out);
    fprintf(out, "A \\ B = "); set_print(&D, out);
    fprintf(out, "Lengths: |A|=%g |B|=%g |AUB|=%g\n", set_length(&S1), set_length(&S2), set_length(&U));

    if (out != stdout) fclose(out);

    set_free(&S1); set_free(&S2);
    set_free(&U); set_free(&I); set_free(&D);
    return 0;
}