#include <iostream>
#include <vector>
#include <string>
#include <set>
#include <algorithm>
#include <iterator>
#include <fstream>
#include <limits>

using namespace std;

// Вычисляет префикс-функцию для образца.
// pi[i] — длина наибольшего собственного префикса строки pattern[0..i],
// который одновременно является её суффиксом.
vector<int> computePrefixFunction(const string& pattern) {
    int m = static_cast<int>(pattern.size());
    vector<int> pi(m, 0); // Для каждого символа сначала предполагаем длину 0.

    for (int i = 1; i < m; ++i) {
        int j = pi[i - 1]; // Длина совпавшего префикса для предыдущей позиции.

        // При несовпадении используем уже вычисленную префикс-функцию,
        // чтобы не начинать сравнение образца с нуля.
        while (j > 0 && pattern[i] != pattern[j]) {
            j = pi[j - 1];
        }

        // Если символы совпали, увеличиваем длину совпавшего префикса.
        if (pattern[i] == pattern[j]) {
            ++j;
        }

        pi[i] = j; // Сохраняем результат для текущей позиции.
    }

    return pi;
}

// Ищет все вхождения образца в тексте алгоритмом КМП.
// Возвращает позиции начала вхождений с нумерацией от 0.
vector<int> kmpSearch(const string& text, const string& pattern) {
    vector<int> positions;
    int n = static_cast<int>(text.size());
    int m = static_cast<int>(pattern.size());

    // Пустой образец не рассматриваем как набор вхождений.
    if (m == 0 || m > n) {
        return positions;
    }

    vector<int> pi = computePrefixFunction(pattern); // Готовим таблицу сдвигов.
    int j = 0; // Количество символов образца, совпавших с текущей частью текста.

    for (int i = 0; i < n; ++i) {
        // Если символы не совпали, откатываемся по префикс-функции.
        // Индекс i текста при этом не уменьшается.
        while (j > 0 && text[i] != pattern[j]) {
            j = pi[j - 1];
        }

        // Продолжаем совпадение, если текущие символы равны.
        if (text[i] == pattern[j]) {
            ++j;
        }

        // Если совпал весь образец, записываем начало найденного вхождения.
        if (j == m) {
            positions.push_back(i - m + 1);
            // Возвращаемся к возможному префиксу, чтобы учитывать перекрытия.
            j = pi[j - 1];
        }
    }

    return positions;
}

// Выводит элементы множества в одну строку.
void printSet(const set<int>& values) {
    if (values.empty()) {
        cout << "(пусто)";
        return;
    }

    for (int value : values) {
        cout << value << ' ';
    }
}

// Демонстрация STL: объединение двух множеств.
void demonstrateSetUnion() {
    set<int> firstSet;
    set<int> secondSet;
    int firstCount, secondCount;

    cout << "\n=== Объединение двух множеств (STL) ===\n";
    cout << "Введите количество элементов первого множества: ";
    if (!(cin >> firstCount) || firstCount < 0) {
        cout << "Ошибка: количество элементов должно быть неотрицательным.\n";
        return;
    }

    cout << "Введите элементы первого множества: ";
    for (int i = 0; i < firstCount; ++i) {
        int value;
        if (!(cin >> value)) {
            cout << "Ошибка ввода элемента.\n";
            return;
        }
        firstSet.insert(value); // set автоматически исключает дубликаты.
    }

    cout << "Введите количество элементов второго множества: ";
    if (!(cin >> secondCount) || secondCount < 0) {
        cout << "Ошибка: количество элементов должно быть неотрицательным.\n";
        return;
    }

    cout << "Введите элементы второго множества: ";
    for (int i = 0; i < secondCount; ++i) {
        int value;
        if (!(cin >> value)) {
            cout << "Ошибка ввода элемента.\n";
            return;
        }
        secondSet.insert(value);
    }

    // set хранит элементы упорядоченно, что требуется алгоритму set_union.
    set<int> result;
    set_union(firstSet.begin(), firstSet.end(),
              secondSet.begin(), secondSet.end(),
              inserter(result, result.begin()));

    cout << "Первое множество: ";
    printSet(firstSet);
    cout << "\nВторое множество: ";
    printSet(secondSet);
    cout << "\nОбъединение множеств: ";
    printSet(result);
    cout << '\n';
}

int main() {
    setlocale(LC_ALL, "Russian");

    cout << "Лабораторная работа №15. Вариант 5\n";
    cout << "Алгоритм Кнута — Морриса — Пратта и STL\n\n";

    // ---------------- Поиск подстроки алгоритмом КМП ----------------
    cout << "=== Поиск подстроки алгоритмом КМП ===\n";
    cout << "Выберите источник текста: 1 — клавиатура, 2 — файл: ";

    int sourceChoice;
    if (!(cin >> sourceChoice) || (sourceChoice != 1 && sourceChoice != 2)) {
        cout << "Ошибка: выберите 1 или 2.\n";
        return 1;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Убираем остаток строки после числа.

    string text;
    if (sourceChoice == 1) {
        cout << "Введите текст: ";
        getline(cin, text); // getline позволяет вводить текст с пробелами.
    } else {
        string fileName;
        cout << "Введите имя текстового файла: ";
        getline(cin, fileName);

        // Открываем файл и считываем весь его текст.
        // Если файл недоступен, предлагаем ввести текст с клавиатуры.
        ifstream inputFile(fileName);
        if (!inputFile) {
            cout << "Не удалось открыть файл. Введите текст с клавиатуры: ";
            getline(cin, text);
        } else {
            string line;
            while (getline(inputFile, line)) {
                if (!text.empty()) text += '\n';
                text += line;
            }
        }
    }

    string pattern;
    cout << "Введите образец для поиска: ";
    getline(cin, pattern);

    if (pattern.empty()) {
        cout << "Ошибка: образец не должен быть пустым.\n";
        return 1;
    }

    vector<int> prefix = computePrefixFunction(pattern);
    vector<int> positions = kmpSearch(text, pattern);

    cout << "\nПрефикс-функция образца: ";
    for (int value : prefix) cout << value << ' ';

    cout << "\nПозиции вхождений (нумерация с 0): ";
    if (positions.empty()) {
        cout << "вхождений не найдено";
    } else {
        for (int position : positions) cout << position << ' ';
    }

    // Дополнительное задание варианта 5 — подсчёт количества вхождений.
    cout << "\nКоличество вхождений образца: " << positions.size() << "\n";

    // ---------------- Обработка множеств средствами STL ----------------
    demonstrateSetUnion();

    return 0;
}
