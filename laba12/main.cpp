#include <iostream>      
#include <clocale>       
#include <vector>        
#include <limits>      
#include <algorithm>    
#include <random>        
#include <chrono>         // Измерение времени выполнения алгоритмов
#include <fstream>        // Запись результатов измерений в CSV-файл
#include <iomanip>        
#include <string>         

using namespace std;      

// Большое значение используется вместо бесконечности.
// Делим максимальное значение на 4, чтобы безопаснее складывать расстояния.
const long long INF = numeric_limits<long long>::max() / 4;

// Структура хранит результат алгоритма Флойда — Уоршелла.
struct FloydResult {
    vector<vector<long long>> dist; // Матрица кратчайших расстояний между всеми парами
    bool hasNegativeCycle = false;  // Признак наличия отрицательного цикла
};

// Класс неориентированного взвешенного графа.
class Graph {
private:
    int vertices;                              // Количество вершин графа
    vector<vector<long long>> adj;             // Матрица смежности с весами рёбер

public:
    // Конструктор создаёт граф с заданным количеством вершин.
    explicit Graph(int count) : vertices(count) {
        // Изначально рёбер нет, поэтому все элементы матрицы равны нулю.
        adj.assign(vertices, vector<long long>(vertices, 0));
    }

    // Возвращает количество вершин графа.
    int getVertexCount() const {
        return vertices;
    }

    // Добавляет ребро между двумя вершинами.
    // Так как граф неориентированный, записываем вес в обе стороны.
    void addEdge(int from, int to, long long weight) {
        if (from < 0 || from >= vertices || to < 0 || to >= vertices) {
            throw out_of_range("Номер вершины находится вне диапазона.");
        }

        if (from == to) {
            throw invalid_argument("В этой программе петли не используются.");
        }

        if (weight == 0) {
            throw invalid_argument("Вес ребра не должен быть равен нулю: 0 означает отсутствие ребра.");
        }

        adj[from][to] = weight; // Ребро из первой вершины во вторую
        adj[to][from] = weight; // Такое же ребро в обратном направлении
    }

    // Алгоритм Дейкстры без priority_queue: сложность O(V^2).
    // Дополнительно сохраняем предшественника каждой вершины для восстановления пути.
    pair<vector<long long>, vector<int>> dijkstraWithPath(int start) const {
        if (start < 0 || start >= vertices) {
            throw out_of_range("Начальная вершина находится вне диапазона.");
        }

        vector<long long> dist(vertices, INF); // Кратчайшие расстояния от start
        vector<int> previous(vertices, -1);    // Предыдущая вершина на кратчайшем пути
        vector<bool> visited(vertices, false);// Обработана ли вершина

        dist[start] = 0;                       // Расстояние от вершины до самой себя равно 0

        // На каждом шаге выбираем одну ближайшую необработанную вершину.
        for (int step = 0; step < vertices; ++step) {
            int current = -1;                  // Пока подходящая вершина не найдена

            // Линейно ищем необработанную вершину с минимальным расстоянием.
            for (int vertex = 0; vertex < vertices; ++vertex) {
                if (!visited[vertex] &&
                    (current == -1 || dist[vertex] < dist[current])) {
                    current = vertex;          // Запоминаем вершину с меньшим расстоянием
                }
            }

            // Если минимальное расстояние бесконечно, остальные вершины недостижимы.
            if (current == -1 || dist[current] == INF) {
                break;                         // Дальше алгоритм выполнять нет смысла
            }

            visited[current] = true;           // Помечаем выбранную вершину обработанной

            // Проверяем все возможные соседние вершины.
            for (int next = 0; next < vertices; ++next) {
                // Ноль в матрице означает, что ребра между вершинами нет.
                if (adj[current][next] != 0 && !visited[next]) {
                    // Проверяем, станет ли путь через current короче известного.
                    long long newDistance = dist[current] + adj[current][next];

                    if (newDistance < dist[next]) {
                        dist[next] = newDistance; // Обновляем кратчайшее расстояние
                        previous[next] = current; // Запоминаем, откуда пришли в next
                    }
                }
            }
        }

        return {dist, previous};               // Возвращаем расстояния и предшественников
    }

    // Восстанавливает путь от start до end по массиву предшественников.
    vector<int> restoreDijkstraPath(int start, int end,
                                   const vector<int>& previous,
                                   const vector<long long>& dist) const {
        vector<int> path;                       // Здесь будет храниться найденный путь

        // Если расстояние бесконечно, конечная вершина недостижима.
        if (end < 0 || end >= vertices || dist[end] == INF) {
            return path;                        // Возвращаем пустой путь
        }

        // Идём от конечной вершины назад к начальной через previous.
        for (int current = end; current != -1; current = previous[current]) {
            path.push_back(current);            // Добавляем текущую вершину в обратный путь

            if (current == start) {             // Дошли до начальной вершины
                break;                          // Завершаем восстановление
            }
        }

        // Если цепочка предшественников не привела к start, путь некорректен.
        if (path.back() != start) {
            return {};                          // Возвращаем пустой путь
        }

        reverse(path.begin(), path.end());      // Переворачиваем путь в правильный порядок
        return path;                            // Возвращаем готовый путь
    }

    // Алгоритм Флойда — Уоршелла для всех пар вершин: сложность O(V^3).
    // После вычислений проверяем отрицательные циклы по диагонали матрицы.
    FloydResult floydWarshall() const {
        vector<vector<long long>> dist(vertices, vector<long long>(vertices, INF));

        // Начальное расстояние от каждой вершины до самой себя равно нулю.
        for (int i = 0; i < vertices; ++i) {
            dist[i][i] = 0;
        }

        // Переносим веса существующих рёбер из матрицы смежности в матрицу расстояний.
        for (int i = 0; i < vertices; ++i) {
            for (int j = 0; j < vertices; ++j) {
                if (adj[i][j] != 0) {
                    dist[i][j] = adj[i][j];
                }
            }
        }

        // Перебираем промежуточную вершину k.
        for (int k = 0; k < vertices; ++k) {
            // Перебираем начальную вершину i.
            for (int i = 0; i < vertices; ++i) {
                // Перебираем конечную вершину j.
                for (int j = 0; j < vertices; ++j) {
                    // Складывать можно только конечные расстояния, а не INF.
                    if (dist[i][k] != INF && dist[k][j] != INF) {
                        // Проверяем маршрут i -> k -> j.
                        long long throughK = dist[i][k] + dist[k][j];

                        if (throughK < dist[i][j]) {
                            dist[i][j] = throughK; // Сохраняем более короткий маршрут
                        }
                    }
                }
            }
        }

        bool negativeCycle = false;             // Пока считаем, что отрицательного цикла нет

        // Отрицательный цикл существует, если dist[i][i] стало меньше нуля.
        for (int i = 0; i < vertices; ++i) {
            if (dist[i][i] < 0) {
                negativeCycle = true;           // Обнаружен отрицательный цикл
                break;                          // Дальнейшая проверка не требуется
            }
        }

        return {dist, negativeCycle};           // Возвращаем матрицу и результат проверки
    }

    // Печатает матрицу кратчайших расстояний.
    static void printDistanceMatrix(const vector<vector<long long>>& dist) {
        cout << "Матрица кратчайших расстояний:\n";

        // Печатаем заголовки столбцов.
        cout << setw(8) << " ";
        for (size_t j = 0; j < dist.size(); ++j) {
            cout << setw(8) << j;
        }
        cout << '\n';

        // Печатаем строки матрицы.
        for (size_t i = 0; i < dist.size(); ++i) {
            cout << setw(8) << i;               // Номер строки — начальная вершина

            for (size_t j = 0; j < dist[i].size(); ++j) {
                if (dist[i][j] == INF) {
                    cout << setw(8) << "INF";   // INF означает отсутствие пути
                } else {
                    cout << setw(8) << dist[i][j]; // Выводим найденное расстояние
                }
            }
            cout << '\n';                      // Переходим к следующей строке
        }
    }

    // Создаёт случайный связный неориентированный граф с положительными весами.
    static Graph makeRandomConnectedGraph(int count, unsigned int seed) {
        Graph graph(count);                    // Создаём пустой граф
        mt19937 generator(seed);               // Генератор случайных чисел с заданным seed
        uniform_int_distribution<int> weightDistribution(1, 20); // Веса от 1 до 20
        uniform_real_distribution<double> chance(0.0, 1.0);       // Вероятность добавления ребра

        // Сначала соединяем вершины цепочкой, чтобы граф точно был связным.
        for (int i = 0; i < count - 1; ++i) {
            graph.addEdge(i, i + 1, weightDistribution(generator));
        }

        // Затем добавляем дополнительные рёбра с вероятностью 25 процентов.
        for (int i = 0; i < count; ++i) {
            for (int j = i + 2; j < count; ++j) {
                if (chance(generator) < 0.25) {
                    graph.addEdge(i, j, weightDistribution(generator));
                }
            }
        }

        return graph;                          // Возвращаем сформированный граф
    }
};

// Печатает путь в формате 0 -> 1 -> 2.
void printPath(const vector<int>& path) {
    if (path.empty()) {                        // Пустой путь означает недостижимую вершину
        cout << "путь отсутствует";
        return;
    }

    for (size_t i = 0; i < path.size(); ++i) {
        if (i > 0) {
            cout << " -> ";                   // Разделитель между вершинами
        }
        cout << path[i];                       // Выводим номер вершины
    }
}

// Проверяет результаты Дейкстры и Флойда — Уоршелла для одной стартовой вершины.
bool compareAlgorithms(const vector<long long>& dijkstraDistances,
                       const vector<vector<long long>>& floydDistances,
                       int start) {
    for (size_t vertex = 0; vertex < dijkstraDistances.size(); ++vertex) {
        if (dijkstraDistances[vertex] != floydDistances[start][vertex]) {
            return false;                      // Найдено несовпадение результатов
        }
    }
    return true;                               // Все расстояния совпали
}

// Выполняет замеры времени для графа заданного размера.
pair<double, double> measureAlgorithms(int vertexCount, unsigned int seed) {
    Graph graph = Graph::makeRandomConnectedGraph(vertexCount, seed); // Создаём тестовый граф
    int start = seed % vertexCount;            // Выбираем стартовую вершину по seed

    // Засекаем время выполнения алгоритма Дейкстры.
    auto dijkstraStart = chrono::high_resolution_clock::now();
    auto dijkstraResult = graph.dijkstraWithPath(start);
    auto dijkstraFinish = chrono::high_resolution_clock::now();

    // Засекаем время выполнения алгоритма Флойда — Уоршелла.
    auto floydStart = chrono::high_resolution_clock::now();
    FloydResult floydResult = graph.floydWarshall();
    auto floydFinish = chrono::high_resolution_clock::now();

    // Переводим длительность измерений в миллисекунды.
    double dijkstraMs = chrono::duration<double, milli>(dijkstraFinish - dijkstraStart).count();
    double floydMs = chrono::duration<double, milli>(floydFinish - floydStart).count();

    // Используем результаты, чтобы явно проверить корректность измеряемых алгоритмов.
    if (floydResult.hasNegativeCycle ||
        !compareAlgorithms(dijkstraResult.first, floydResult.dist, start)) {
        cerr << "Ошибка: результаты алгоритмов не совпали при V = " << vertexCount << '\n';
    }

    return {dijkstraMs, floydMs};            // Возвращаем время двух алгоритмов
}

// Часть 1. Демонстрация алгоритма Дейкстры с восстановлением пути.
void demonstrateDijkstra() {
    cout << "\n========== ЧАСТЬ 1. АЛГОРИТМ ДЕЙКСТРЫ ==========" << '\n';

    Graph graph(6);                           // Создаём граф из шести вершин

    // Добавляем рёбра из примера, используя положительные веса.
    graph.addEdge(0, 1, 4);
    graph.addEdge(0, 2, 2);
    graph.addEdge(1, 2, 1);
    graph.addEdge(1, 3, 5);
    graph.addEdge(2, 3, 8);
    graph.addEdge(2, 4, 10);
    graph.addEdge(3, 4, 2);
    graph.addEdge(3, 5, 6);
    graph.addEdge(4, 5, 3);

    int start = 0;                             // Начинаем поиск из вершины 0
    auto result = graph.dijkstraWithPath(start); // Получаем расстояния и предшественников
    const vector<long long>& dist = result.first; // Ссылка на массив расстояний
    const vector<int>& previous = result.second; // Ссылка на массив предшественников

    cout << "Кратчайшие расстояния и пути от вершины " << start << ":\n";

    // Выводим расстояние и восстановленный путь до каждой вершины.
    for (int end = 0; end < graph.getVertexCount(); ++end) {
        cout << "До вершины " << end << ": ";

        if (dist[end] == INF) {
            cout << "недостижима\n";          // Отдельно обрабатываем недостижимую вершину
        } else {
            cout << "расстояние = " << dist[end] << ", путь: ";
            vector<int> path = graph.restoreDijkstraPath(start, end, previous, dist);
            printPath(path);                    // Показываем восстановленный путь
            cout << '\n';
        }
    }
}

// Часть 2. Демонстрация Флойда — Уоршелла и обнаружения отрицательного цикла.
void demonstrateFloydWarshall() {
    cout << "\n========== ЧАСТЬ 2. АЛГОРИТМ ФЛОЙДА — УОРШЕЛЛА ==========" << '\n';

    Graph normalGraph(4);                     // Создаём обычный неориентированный граф
    normalGraph.addEdge(0, 1, 3);
    normalGraph.addEdge(0, 2, 6);
    normalGraph.addEdge(1, 2, 2);
    normalGraph.addEdge(1, 3, 4);
    normalGraph.addEdge(2, 3, 1);

    FloydResult normalResult = normalGraph.floydWarshall(); // Считаем все кратчайшие расстояния
    Graph::printDistanceMatrix(normalResult.dist);          // Выводим полученную матрицу

    if (normalResult.hasNegativeCycle) {
        cout << "В графе обнаружен отрицательный цикл.\n";
    } else {
        cout << "Отрицательные циклы не обнаружены.\n";
    }

    // Отдельно создаём граф с отрицательным ребром.
    // В неориентированном графе отрицательное ребро образует отрицательный цикл:
    // по нему можно пройти туда и обратно, получив отрицательную сумму весов.
    Graph negativeGraph(3);
    negativeGraph.addEdge(0, 1, -2);
    negativeGraph.addEdge(1, 2, 4);

    FloydResult negativeResult = negativeGraph.floydWarshall(); // Проверяем отрицательный цикл

    if (negativeResult.hasNegativeCycle) {
        cout << "Проверочный граф: обнаружен отрицательный цикл.\n";
    } else {
        cout << "Проверочный граф: отрицательные циклы не обнаружены.\n";
    }
}

// Часть 3. Сравнение алгоритмов на случайном графе из 20 вершин.
void demonstrateComparison() {
    cout << "\n========== ЧАСТЬ 3. СРАВНИТЕЛЬНЫЙ АНАЛИЗ ==========" << '\n';

    const int vertexCount = 20;               // По заданию используем 20 вершин
    const unsigned int seed = 2025;           // Фиксированный seed для повторяемого результата
    Graph graph = Graph::makeRandomConnectedGraph(vertexCount, seed);

    mt19937 generator(seed);                  // Генератор для выбора стартовой вершины
    uniform_int_distribution<int> startDistribution(0, vertexCount - 1);
    int start = startDistribution(generator); // Случайная стартовая вершина

    auto dijkstraResult = graph.dijkstraWithPath(start); // Запускаем Дейкстру
    FloydResult floydResult = graph.floydWarshall();      // Запускаем Флойда — Уоршелла

    cout << "Количество вершин: " << vertexCount << '\n';
    cout << "Стартовая вершина для Дейкстры: " << start << '\n';

    // Сверяем расстояния от выбранной вершины, полученные двумя алгоритмами.
    bool resultsMatch = compareAlgorithms(dijkstraResult.first, floydResult.dist, start);
    cout << "Совпадение расстояний Дейкстры и Флойда — Уоршелла: "
         << (resultsMatch ? "ДА" : "НЕТ") << '\n';

    // Показываем несколько примеров кратчайших расстояний и путей.
    cout << "Примеры путей от вершины " << start << ":\n";
    for (int end = 0; end < min(vertexCount, 6); ++end) {
        cout << "До " << end << ": расстояние = " << dijkstraResult.first[end]
             << ", путь: ";
        vector<int> path = graph.restoreDijkstraPath(start, end,
                                                    dijkstraResult.second,
                                                    dijkstraResult.first);
        printPath(path);
        cout << '\n';
    }

    // Для контрольного запуска сравниваем и матрицу Флойда с расстояниями Дейкстры.
    if (floydResult.hasNegativeCycle) {
        cout << "В случайном графе обнаружен отрицательный цикл.\n";
    } else {
        cout << "В случайном графе отрицательных циклов нет.\n";
    }
}

// Измеряет время для V = 10, 20, 50 и 100 и записывает таблицу в CSV.
void runBenchmark() {
    cout << "\n========== ИЗМЕРЕНИЕ ВРЕМЕНИ ==========" << '\n';

    const vector<int> sizes = {10, 20, 50, 100}; // Размеры графов из задания
    ofstream csv("benchmark.csv");              // Открываем файл с результатами

    if (!csv.is_open()) {                        // Проверяем, удалось ли создать файл
        cerr << "Не удалось создать benchmark.csv\n";
        return;
    }

    csv << "V,Dijkstra_ms,FloydWarshall_ms\n";  // Заголовки столбцов CSV
    cout << left << setw(10) << "V"
         << setw(20) << "Дейкстра (мс)"
         << setw(24) << "Флойд — Уоршелл (мс)" << '\n';

    // Выполняем измерения для каждого размера графа.
    for (int size : sizes) {
        pair<double, double> times = measureAlgorithms(size, 1000 + size);

        cout << left << setw(10) << size
             << setw(20) << fixed << setprecision(6) << times.first
             << setw(24) << fixed << setprecision(6) << times.second << '\n';

        // Сохраняем числовые результаты в CSV для построения графика.
        csv << size << ',' << setprecision(10) << times.first << ',' << times.second << '\n';
    }

    csv.close();                                // Закрываем файл после записи
    cout << "Результаты измерений сохранены в benchmark.csv\n";
}

// Главная функция — точка входа в программу.
int main() {
    setlocale(LC_ALL, "Russian");               // Включаем поддержку русского текста в консоли

    try {                                       // Перехватываем возможные ошибки программы
        demonstrateDijkstra();                  // Выполняем первую часть задания
        demonstrateFloydWarshall();             // Выполняем вторую часть задания
        demonstrateComparison();                // Выполняем сравнение алгоритмов
        runBenchmark();                         // Измеряем время для разных размеров графа
    } catch (const exception& error) {           // Ловим стандартные исключения
        cerr << "Ошибка: " << error.what() << '\n'; // Выводим сообщение об ошибке
        return 1;                               // Возвращаем код ошибки
    }

    cout << "\nРабота программы завершена.\n"; // Сообщаем об успешном завершении
    return 0;                                   // Код 0 означает успешное выполнение
}
