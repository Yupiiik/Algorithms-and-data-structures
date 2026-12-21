
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;

// Общий интерфейс: каждая фигура умеет вычислять площадь и периметр.
// Базовый абстрактный класс: задаёт единый набор операций для всех геометрических фигур.
class Shape {
public:
    virtual ~Shape() = default; // Виртуальный деструктор для корректного удаления производных объектов.
    // Чисто виртуальные методы делают Shape абстрактным: объект этого класса создать нельзя.
    virtual string type() const = 0;
    virtual double area() const = 0;
    virtual double perimeter() const = 0;
    virtual void print() const = 0;
    virtual void save(ofstream& out) const = 0;
};

// Класс круга наследует общий интерфейс Shape и реализует его методы для круга.
class Circle : public Shape {
    double r;
public:
    // Конструктор сохраняет радиус и сразу проверяет, что он имеет допустимое значение.
    explicit Circle(double radius) : r(radius) {
        if (r <= 0) throw invalid_argument("Радиус должен быть больше нуля.");
    }
    string type() const override { return "Круг"; }
    // acos(-1.0) используется для получения числа π из стандартной математической библиотеки.
    double area() const override { return acos(-1.0) * r * r; }
    double perimeter() const override { return 2 * acos(-1.0) * r; }
    void print() const override {
        cout << type() << ": радиус " << r << ", площадь " << area()
            << ", периметр " << perimeter() << '\n';
    }
    void save(ofstream& out) const override { out << "CIRCLE " << r << '\n'; }
};

// Прямоугольник хранит две стороны; площадь и периметр вычисляются по формулам геометрии.
class Rectangle : public Shape {
    double a, b;
public:
    Rectangle(double length, double width) : a(length), b(width) {
        if (a <= 0 || b <= 0) throw invalid_argument("Стороны должны быть больше нуля.");
    }
    string type() const override { return "Прямоугольник"; }
    double area() const override { return a * b; }
    double perimeter() const override { return 2 * (a + b); }
    void print() const override {
        cout << type() << ": стороны " << a << " и " << b << ", площадь " << area()
            << ", периметр " << perimeter() << '\n';
    }
    void save(ofstream& out) const override { out << "RECTANGLE " << a << ' ' << b << '\n'; }
};

// Треугольник хранит длины трёх сторон и проверяет возможность существования такой фигуры.
class Triangle : public Shape {
    double a, b, c;
public:
    Triangle(double x, double y, double z) : a(x), b(y), c(z) {
        if (a <= 0 || b <= 0 || c <= 0)
            throw invalid_argument("Стороны треугольника должны быть положительными.");
        if (a + b <= c || a + c <= b || b + c <= a)
            throw invalid_argument("Эти стороны не образуют треугольник.");
    }
    string type() const override { return "Треугольник"; }
    double perimeter() const override { return a + b + c; }
    // Для вычисления площади по трём сторонам используется формула Герона.
    double area() const override {
        double p = perimeter() / 2;
        return sqrt(p * (p - a) * (p - b) * (p - c)); // Формула Герона: p — полупериметр.
    }
    void print() const override {
        cout << type() << ": стороны " << a << ", " << b << ", " << c
            << ", площадь " << area() << ", периметр " << perimeter() << '\n';
    }
    void save(ofstream& out) const override { out << "TRIANGLE " << a << ' ' << b << ' ' << c << '\n'; }
};

// По текстовому обозначению типа создаётся соответствующий объект.
// Это позволяет восстановить разные производные классы из одного файла.
unique_ptr<Shape> makeShape(const string& kind, istringstream& row) {
    double a, b, c;
    if (kind == "CIRCLE") {
        if (!(row >> a)) throw runtime_error("Некорректная запись круга.");
        return make_unique<Circle>(a);
    }
    if (kind == "RECTANGLE") {
        if (!(row >> a >> b)) throw runtime_error("Некорректная запись прямоугольника.");
        return make_unique<Rectangle>(a, b);
    }
    if (kind == "TRIANGLE") {
        if (!(row >> a >> b >> c)) throw runtime_error("Некорректная запись треугольника.");
        return make_unique<Triangle>(a, b, c);
    }
    throw runtime_error("Неизвестный тип фигуры: " + kind);
}

// Ввод числа с повторным запросом при ошибке.
// Функция повторяет запрос, пока пользователь не введёт корректное положительное число.
double readPositive(const string& prompt) {
    while (true) {
        cout << prompt;
        string line; getline(cin, line);
        try {
            istringstream in(line);
            double value; char extra;
            if (!(in >> value) || (in >> extra)) throw invalid_argument("Введите одно число.");
            if (!isfinite(value) || value <= 0) throw out_of_range("Число должно быть положительным.");
            return value;
        }
        catch (const exception& e) {
            cout << "Ошибка ввода: " << e.what() << " Повторите.\n";
        }
    }
}

// Отдельная функция проверяет ввод целых чисел для пунктов меню и индексов.
int readInt(const string& prompt) {
    while (true) {
        cout << prompt;
        string line; getline(cin, line);
        try {
            istringstream in(line);
            int value; char extra;
            if (!(in >> value) || (in >> extra)) throw invalid_argument("Введите целое число.");
            return value;
        }
        catch (const invalid_argument& e) {
            cout << "Ошибка ввода: " << e.what() << " Повторите.\n";
        }
    }
}

// Класс-коллекция отвечает за хранение фигур и все операции над набором объектов.
class ShapeCollection {
    vector<unique_ptr<Shape>> items; // Контейнер STL хранит фигуры разных производных типов.
public:
    // unique_ptr передаёт владение объектом коллекции и автоматически освобождает память.
    void add(unique_ptr<Shape> item) { items.push_back(move(item)); cout << "Фигура добавлена.\n"; }

    // Выводим элементы с индексами, чтобы пользователь мог выбрать фигуру для удаления.
    void show() const {
        if (items.empty()) throw logic_error("Коллекция пуста.");
        for (size_t i = 0; i < items.size(); ++i) {
            cout << '[' << i << "] ";
            items[i]->print(); // Вызов переопределённого метода через базовый указатель.
        }
    }

    // stable_sort упорядочивает фигуры по площади, сохраняя исходный порядок при равных значениях.
    void sortArea() {
        if (items.empty()) throw logic_error("Нельзя сортировать пустую коллекцию.");
        // Лямбда-функция задаёт правило сравнения двух фигур для алгоритма сортировки.
        stable_sort(items.begin(), items.end(), [](const auto& x, const auto& y) {
            return x->area() < y->area();
            });
        cout << "Сортировка по площади выполнена.\n";
    }

    // Здесь тот же принцип сортировки, но сравнение выполняется по периметру.
    void sortPerimeter() {
        if (items.empty()) throw logic_error("Нельзя сортировать пустую коллекцию.");
        stable_sort(items.begin(), items.end(), [](const auto& x, const auto& y) {
            return x->perimeter() < y->perimeter();
            });
        cout << "Сортировка по периметру выполнена.\n";
    }

    // Поиск по типу перебирает коллекцию и сравнивает название каждой фигуры с запросом.
    void findType(const string& wanted) const {
        if (items.empty()) throw logic_error("Коллекция пуста.");
        bool found = false;
        for (const auto& x : items) if (x->type() == wanted) { x->print(); found = true; }
        if (!found) cout << "Фигуры такого типа не найдены.\n";
    }

    // При сравнении площадей используется небольшая погрешность из-за особенностей double.
    void findArea(double wanted) const {
        if (items.empty()) throw logic_error("Коллекция пуста.");
        bool found = false;
        for (const auto& x : items)
            if (abs(x->area() - wanted) < 0.0001) { x->print(); found = true; }
        if (!found) cout << "Фигуры с такой площадью не найдены.\n";
    }

    void remove(int index) {
        if (index < 0 || index >= static_cast<int>(items.size()))
            throw out_of_range("Индекс находится вне диапазона.");
        items.erase(items.begin() + index);
        cout << "Фигура удалена.\n";
    }

    // Сохраняем сначала количество объектов, затем тип и параметры каждой фигуры.
    void save(const string& filename) const {
        ofstream out(filename);
        if (!out) throw runtime_error("Не удалось открыть файл для записи: " + filename);
        out << items.size() << '\n';
        for (const auto& x : items) x->save(out);
        if (!out.good()) throw runtime_error("Ошибка записи файла: " + filename);
        cout << "Данные сохранены в " << filename << ".\n";
    }

    // Сначала загружаем фигуры во временный вектор; текущая коллекция заменяется только при успехе.
    void load(const string& filename) {
        ifstream in(filename);
        if (!in) throw runtime_error("Не удалось открыть файл: " + filename);
        size_t count;
        if (!(in >> count)) throw runtime_error("Некорректный заголовок файла.");
        string line; getline(in, line);
        vector<unique_ptr<Shape>> restored;
        for (size_t i = 0; i < count; ++i) {
            if (!getline(in, line)) throw runtime_error("Недостаточно записей в файле.");
            istringstream row(line); string kind;
            if (!(row >> kind)) throw runtime_error("Пустая запись в файле.");
            restored.push_back(makeShape(kind, row));
        }
        items = move(restored); // Перемещаем готовый набор в основную коллекцию; старые данные заменяются только после успешной загрузки.
        cout << "Загружено фигур: " << items.size() << ".\n";
    }

    void clear() { items.clear(); cout << "Коллекция очищена.\n"; }
    bool empty() const { return items.empty(); }
};

// Отдельная функция меню упрощает основной цикл программы.
void menu() {
    cout << "\n===== КОЛЛЕКЦИЯ ГЕОМЕТРИЧЕСКИХ ФИГУР =====\n"
        << "1. Добавить круг\n2. Добавить прямоугольник\n3. Добавить треугольник\n"
        << "4. Показать фигуры\n5. Сортировать по площади\n6. Сортировать по периметру\n"
        << "7. Найти по типу\n8. Найти по площади\n9. Удалить по индексу\n"
        << "10. Сохранить в файл\n11. Загрузить из файла\n12. Очистить коллекцию\n0. Выход\n";
}

// Главная функция управляет меню и направляет выполнение к нужным операциям коллекции.
int main() {
    setlocale(LC_ALL, "");
    ShapeCollection collection;
    cout << "Лабораторная работа №17. Вариант 5. Продвинутый уровень\n";
    bool running = true;
    while (running) {
        menu();
        int choice = readInt("Выберите действие: ");
        // Ошибки отдельных операций перехватываются здесь, поэтому приложение не завершается сразу.
        try {
            switch (choice) {
            case 1:
                collection.add(make_unique<Circle>(readPositive("Радиус: ")));
                break;
            case 2: {
                double a = readPositive("Длина: "), b = readPositive("Ширина: ");
                collection.add(make_unique<Rectangle>(a, b));
                break;
            }
            case 3: {
                double a = readPositive("Сторона 1: "), b = readPositive("Сторона 2: ");
                double c = readPositive("Сторона 3: ");
                collection.add(make_unique<Triangle>(a, b, c));
                break;
            }
            case 4: collection.show(); break;
            case 5: collection.sortArea(); break;
            case 6: collection.sortPerimeter(); break;
            case 7: {
                cout << "1 — Круг, 2 — Прямоугольник, 3 — Треугольник\n";
                int t = readInt("Тип: ");
                if (t == 1) collection.findType("Круг");
                else if (t == 2) collection.findType("Прямоугольник");
                else if (t == 3) collection.findType("Треугольник");
                else throw out_of_range("Нет такого типа фигуры.");
                break;
            }
            case 8: collection.findArea(readPositive("Искомая площадь: ")); break;
            case 9:
                if (collection.empty()) throw logic_error("Коллекция пуста, удалять нечего.");
                collection.remove(readInt("Индекс (с нуля): "));
                break;
            case 10: {
                cout << "Имя файла (Enter — shapes.txt): ";
                string name; getline(cin, name);
                collection.save(name.empty() ? "shapes.txt" : name);
                break;
            }
            case 11: {
                cout << "Имя файла (Enter — shapes.txt): ";
                string name; getline(cin, name);
                collection.load(name.empty() ? "shapes.txt" : name);
                break;
            }
            case 12: collection.clear(); break;
            case 0: running = false; cout << "Работа завершена.\n"; break;
            default: throw out_of_range("Выберите пункт меню от 0 до 12.");
            }
        }
        catch (const exception& e) {
            cerr << "Ошибка: " << e.what() << '\n'; // После ошибки меню продолжает работать.
        }
    }
    return 0;
}
