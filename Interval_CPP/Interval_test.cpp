/* Interval_test.cpp
 * Тестування C++ реалізації
 */

#include "Intervalcpp.h"
#include <iostream>
#include <fstream>
#include <limits>
#include <vector>

// --- Функція для читання нерівності з консолі ---
void read_ineq_from_console(QuadraticIneq &q) {
    std::cout << "\n--- Введення квадратної нерівності ax^2 + bx + c (type) 0 ---\n";
    std::cout << "Введіть коефіцієнти a, b, c: ";
    if (!(std::cin >> q.a >> q.b >> q.c)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cerr << "Помилка вводу коефіцієнтів. Використовуємо a=1, b=0, c=-4\n";
        q.a = 1; q.b = 0; q.c = -4;
    }

    int type_val;
    std::cout << "Введіть тип нерівності (0:GT > , 1:LT < , 2:GE >= , 3:LE <= , 4:EQ = , 5:NE != ): ";
    if (!(std::cin >> type_val) || type_val < 0 || type_val > 5) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cerr << "Некоректний тип. Використовуємо GT (0).\n";
        type_val = 0;
    }
    q.type = (IneqType)type_val;
}

// --- Функція для читання нерівностей з файлу ---
bool load_ineq_from_file(std::vector<QuadraticIneq>& list, const char* fname) {
    std::ifstream fin(fname);
    if (!fin) {
        std::cerr << "Не вдалося відкрити " << fname << "\n";
        return false;
    }

    size_t count;
    if (!(fin >> count)) {
        std::cerr << "Помилка читання кількості нерівностей.\n";
        return false;
    }

    std::cout << "Читання " << count << " нерівностей з файлу " << fname << "...\n";

    for (size_t i = 0; i < count; ++i) {
        double a, b, c;
        int type_val;
        if (!(fin >> a >> b >> c >> type_val)) {
            std::cerr << "Помилка читання нерівності #" << i + 1 << "\n";
            break;
        }
        QuadraticIneq q;
        q.a = a; q.b = b; q.c = c;
        if (type_val >= 0 && type_val <= 5) {
            q.type = (IneqType)type_val;
            list.push_back(q);
        } else {
            std::cerr << "Некоректний тип нерівності (" << type_val << ") для #" << i + 1 << ". Пропускаємо.\n";
        }
    }
    return true;
}

// --- Хелпер для друку значка ---
std::string get_ineq_symbol(IneqType type) {
    switch (type) {
        case GT_: return ">";
        case LT_: return "<";
        case GE_: return ">=";
        case LE_: return "<=";
        case EQ_: return "=";
        case NE_: return "!=";
    }
    return "?";
}
// ---------------------------------------------

int main() {
    std::cout << "Interval C++ test harness\n";
    std::cout << "Виберіть режим тесту:\n1 - SetIntervals (консоль)\n2 - SetIntervals (файл Interval_test.dat)\n3 - QuadraticIneq (консоль)\n4 - QuadraticIneq (файл Quadratic_test.dat)\n> ";
    int mode;
    if (!(std::cin >> mode)) mode = 1;

    // --- Режим 3 або 4: Тестування QuadraticIneq ---
    if (mode == 3 || mode == 4) {
        std::vector<QuadraticIneq> ineq_list;

        if (mode == 3) {
            // Режим 3: Читання однієї нерівності з консолі
            QuadraticIneq q;
            read_ineq_from_console(q);
            ineq_list.push_back(q);
        } else {
            // Режим 4: Читання нерівностей з файлу
            load_ineq_from_file(ineq_list, "Quadratic_test.dat");
        }

        if (ineq_list.empty()) {
            std::cerr << "Немає нерівностей для розв'язання.\n";
            return 1;
        }

        std::ofstream fout("Quadratic_result.txt");

        std::cout << "\n--- Результати розв'язання нерівностей ---\n";
        if (fout) fout << "--- Результати розв'язання нерівностей ---\n";

        for (size_t i = 0; i < ineq_list.size(); ++i) {
            const QuadraticIneq& q = ineq_list[i];
            SetIntervals solution = q.solve();
            std::string symbol = get_ineq_symbol(q.type);

            // Вивід в консоль
            std::cout << "[" << i+1 << "] " << q.a << "x^2 + " << q.b << "x + " << q.c << " " << symbol << " 0\n";
            std::cout << "  Розв'язок: "; solution.print(std::cout);
            std::cout << "\n  Довжина: " << solution.length() << "\n";

            // Вивід у файл
            if (fout) {
                fout << "[" << i+1 << "] " << q.a << "x^2 + " << q.b << "x + " << q.c << " " << symbol << " 0\n";
                fout << "  Розв'язок: "; solution.print(fout); fout << "\n";
                fout << "  Довжина: " << solution.length() << "\n";
            }
        }
        return 0;
    }
    // -------------------------------------------

    // --- Режими 1 і 2 (SetIntervals operations) залишаються незмінними ---
    SetIntervals A,B;
    if (mode == 1) {
        size_t n;
        std::cout << "Кількість інтервалів для A: "; std::cin >> n;
        for (size_t i=0;i<n;++i) {
            double a,bv; int flags; std::cin >> a >> bv >> flags;
            Intervalcpp I; I.flags = flags;
            I.a = (flags & NEG_INF) ? -INFINITY : a;
            I.b = (flags & POS_INF) ? INFINITY : bv;
            A.add_interval(I);
        }
        std::cout << "Кількість інтервалів для B: "; std::cin >> n;
        for (size_t i=0;i<n;++i) {
            double a,bv; int flags; std::cin >> a >> bv >> flags;
            Intervalcpp I; I.flags = flags;
            I.a = (flags & NEG_INF) ? -INFINITY : a;
            I.b = (flags & POS_INF) ? INFINITY : bv;
            B.add_interval(I);
        }
    } else {
        std::ifstream fin("Interval_test.dat");
        if (!fin) { std::cerr << "Не вдалося відкрити Interval_test.dat\n"; return 1; }
        size_t cnt; fin >> cnt;
        for (size_t i=0;i<cnt;++i) {
            double a,bv; int flags; fin >> a >> bv >> flags;
            Intervalcpp I; I.flags = flags;
            I.a = (flags & NEG_INF) ? -INFINITY : a;
            I.b = (flags & POS_INF) ? INFINITY : bv;
            A.add_interval(I);
        }
        /* For brevity: only one set is read. */
    }

    auto U = A.set_union(B);
    auto I = A.set_intersection(B);
    auto D = A.set_difference(B);

    std::ofstream fout("Interval_result.txt");
    std::cout << "\n--- Результати операцій над множинами ---\n";
    std::cout << "A: "; A.print(std::cout); std::cout << "\n";
    std::cout << "B: "; B.print(std::cout); std::cout << "\n";
    std::cout << "A U B: "; U.print(std::cout); std::cout << "\n";
    std::cout << "A ^ B: "; I.print(std::cout); std::cout << "\n";
    std::cout << "A \\ B: "; D.print(std::cout); std::cout << "\n";

    if (fout) {
        fout << "A: "; A.print(fout); fout << "\n";
        fout << "B: "; B.print(fout); fout << "\n";
        fout << "A U B: "; U.print(fout); fout << "\n";
        fout << "A ^ B: "; I.print(fout); fout << "\n";
        fout << "A \\ B: "; D.print(fout); fout << "\n";
    }
    return 0;
}