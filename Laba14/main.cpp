#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <limits>

using namespace std;
using namespace chrono;

// Решение задачи о рюкзаке для варианта 5:
// одномерный массив ДП, вывод только максимальной стоимости.
int knapsackOneDimensional(const vector<int>& weights,
                           const vector<int>& values,
                           int capacity,
                           vector<int>& dp) {
    dp.assign(capacity + 1, 0); // dp[w] — лучшая стоимость при вместимости w.

    // Обрабатываем предметы по очереди.
    for (size_t i = 0; i < weights.size(); ++i) {
        // Идём от большей вместимости к меньшей,
        // чтобы каждый предмет можно было использовать только один раз.
        for (int w = capacity; w >= weights[i]; --w) {
            dp[w] = max(dp[w], dp[w - weights[i]] + values[i]);
        }
    }

    return dp[capacity]; // Максимальная стоимость для полной вместимости.
}

// Наивное рекурсивное решение LCS без мемоизации — требование варианта 5.
int lcsRecursive(const string& x, const string& y, int i, int j) {
    if (i == 0 || j == 0) { // Если одна строка закончилась, общая длина равна нулю.
        return 0;
    }

    if (x[i - 1] == y[j - 1]) { // Последние символы совпали.
        return 1 + lcsRecursive(x, y, i - 1, j - 1);
    }

    // Иначе пробуем исключить последний символ сначала из одной,
    // затем из другой строки и выбираем лучший результат.
    return max(lcsRecursive(x, y, i - 1, j),
               lcsRecursive(x, y, i, j - 1));
}

// Рекурсивное решение LCS с мемоизацией (top-down).
int lcsMemo(const string& x, const string& y, int i, int j,
            vector<vector<int>>& memo) {
    if (i == 0 || j == 0) {
        return 0;
    }

    if (memo[i][j] != -1) { // Если подзадача уже решена, используем сохранённый ответ.
        return memo[i][j];
    }

    if (x[i - 1] == y[j - 1]) {
        memo[i][j] = 1 + lcsMemo(x, y, i - 1, j - 1, memo);
    } else {
        memo[i][j] = max(lcsMemo(x, y, i - 1, j, memo),
                         lcsMemo(x, y, i, j - 1, memo));
    }

    return memo[i][j];
}

// Табличный алгоритм LCS (bottom-up).
// Таблица также нужна для вывода наглядных результатов и восстановления строки.
int lcsTable(const string& x, const string& y,
             vector<vector<int>>& dp) {
    int m = static_cast<int>(x.size());
    int n = static_cast<int>(y.size());
    dp.assign(m + 1, vector<int>(n + 1, 0));

    for (int i = 1; i <= m; ++i) {
        for (int j = 1; j <= n; ++j) {
            if (x[i - 1] == y[j - 1]) {
                dp[i][j] = dp[i - 1][j - 1] + 1;
            } else {
                dp[i][j] = max(dp[i - 1][j], dp[i][j - 1]);
            }
        }
    }

    return dp[m][n];
}

// Восстановление одной наибольшей общей подпоследовательности по таблице.
string restoreLCS(const string& x, const string& y,
                   const vector<vector<int>>& dp) {
    int i = static_cast<int>(x.size());
    int j = static_cast<int>(y.size());
    string result;

    while (i > 0 && j > 0) {
        if (x[i - 1] == y[j - 1]) {
            result.push_back(x[i - 1]);
            --i;
            --j;
        } else if (dp[i - 1][j] >= dp[i][j - 1]) {
            --i;
        } else {
            --j;
        }
    }

    reverse(result.begin(), result.end()); // Символы собирались с конца к началу.
    return result;
}

// Вывод одномерного массива, полученного при решении задачи о рюкзаке.
void printKnapsackDP(const vector<int>& dp) {
    cout << "\nИтоговый одномерный массив ДП:\n";
    for (size_t i = 0; i < dp.size(); ++i) {
        cout << setw(4) << i;
    }
    cout << "\n";
    for (int value : dp) {
        cout << setw(4) << value;
    }
    cout << "\n";
}

// Вывод таблицы ДП для LCS.
void printLCSTable(const string& x, const string& y,
                   const vector<vector<int>>& dp) {
    cout << "\nТаблица ДП для LCS:\n";
    cout << setw(5) << ' ';
    for (char ch : y) cout << setw(4) << ch;
    cout << "\n";

    for (size_t i = 0; i < dp.size(); ++i) {
        if (i == 0) cout << setw(5) << ' ';
        else cout << setw(5) << x[i - 1];

        for (int value : dp[i]) {
            cout << setw(4) << value;
        }
        cout << "\n";
    }
}

// Измерение времени алгоритмов LCS на строках заданной длины.
void comparePerformance() {
    cout << "\n=== Сравнение производительности LCS ===\n";
    cout << left << setw(14) << "Длина строк"
         << setw(22) << "Рекурсия, нс"
         << setw(22) << "Мемоизация, нс"
         << setw(22) << "Табличный, нс" << "\n";

    // Набор небольших размеров: наивная рекурсия имеет экспоненциальную сложность.
    const vector<int> lengths = {6, 8, 10, 12, 14, 16};

    for (int length : lengths) {
        string x, y;
        // Строки с разными чередующимися символами создают достаточно подзадач.
        for (int i = 0; i < length; ++i) {
            x += 'A';
            y += 'B';
        }

        auto start = high_resolution_clock::now();
        volatile int recursiveResult = lcsRecursive(x, y, length, length);
        auto finish = high_resolution_clock::now();
        auto recursiveTime = duration_cast<nanoseconds>(finish - start).count();

        vector<vector<int>> memo(length + 1, vector<int>(length + 1, -1));
        start = high_resolution_clock::now();
        volatile int memoResult = lcsMemo(x, y, length, length, memo);
        finish = high_resolution_clock::now();
        auto memoTime = duration_cast<nanoseconds>(finish - start).count();

        vector<vector<int>> table;
        start = high_resolution_clock::now();
        volatile int tableResult = lcsTable(x, y, table);
        finish = high_resolution_clock::now();
        auto tableTime = duration_cast<nanoseconds>(finish - start).count();

        // Результаты всех трёх способов должны совпадать.
        if (recursiveResult != memoResult || memoResult != tableResult) {
            cout << "Ошибка: результаты алгоритмов не совпадают.\n";
            return;
        }

        cout << left << setw(14) << length
             << setw(22) << recursiveTime
             << setw(22) << memoTime
             << setw(22) << tableTime << "\n";
    }
}

int main() {
    setlocale(LC_ALL, "Russian");

    cout << "Лабораторная работа №14. Вариант 5\n";
    cout << "Динамическое программирование: рюкзак и LCS\n\n";

    // -------------------- Задача о рюкзаке --------------------
    int n, capacity;
    cout << "=== Задача о рюкзаке (0/1) ===\n";
    cout << "Введите количество предметов: ";
    if (!(cin >> n) || n <= 0) {
        cout << "Ошибка: количество предметов должно быть положительным.\n";
        return 1;
    }

    cout << "Введите вместимость рюкзака: ";
    if (!(cin >> capacity) || capacity < 0) {
        cout << "Ошибка: вместимость не может быть отрицательной.\n";
        return 1;
    }

    vector<int> weights(n), values(n);
    for (int i = 0; i < n; ++i) {
        cout << "Предмет " << i << " — вес и ценность: ";
        if (!(cin >> weights[i] >> values[i]) || weights[i] <= 0 || values[i] < 0) {
            cout << "Ошибка: вес должен быть положительным, ценность — неотрицательной.\n";
            return 1;
        }
    }

    vector<int> knapsackDP;
    int maxValue = knapsackOneDimensional(weights, values, capacity, knapsackDP);
    cout << "Максимальная стоимость содержимого рюкзака: " << maxValue << "\n";
    printKnapsackDP(knapsackDP);

    // -------------------- Задача LCS --------------------
    cout << "\n=== Наибольшая общая подпоследовательность (LCS) ===\n";
    string x, y;
    cout << "Введите строку X (латинские символы без пробелов): ";
    cin >> x;
    cout << "Введите строку Y (латинские символы без пробелов): ";
    cin >> y;

    int recursiveLength = lcsRecursive(x, y,
        static_cast<int>(x.size()), static_cast<int>(y.size()));

    vector<vector<int>> lcsDP;
    int tableLength = lcsTable(x, y, lcsDP);
    string subsequence = restoreLCS(x, y, lcsDP);

    cout << "Длина LCS (рекурсивный алгоритм): " << recursiveLength << "\n";
    cout << "Длина LCS (табличный алгоритм): " << tableLength << "\n";
    cout << "Одна из наибольших общих подпоследовательностей: "
         << subsequence << "\n";
    printLCSTable(x, y, lcsDP);

    // Сравнение времени работы на небольших тестовых строках.
    comparePerformance();

    return 0;
}
