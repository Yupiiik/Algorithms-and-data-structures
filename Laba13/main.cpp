#include <iostream>
#include <vector>
#include <algorithm>
#include <random>
#include <chrono>
#include <iomanip>
#include <string>

using namespace std;

// Одно ребро неориентированного взвешенного графа.
struct Edge {
    int from;       // Начальная вершина
    int to;         // Конечная вершина
    int weight;     // Вес ребра
};

// Результат построения минимального остовного леса.
struct MSTResult {
    vector<Edge> edges;             // Рёбра, вошедшие в остов
    int totalWeight = 0;             // Суммарный вес выбранных рёбер
    vector<vector<int>> components; // Компоненты связности исходного графа
};

// Класс неориентированного взвешенного графа.
class Graph {
private:
    int vertexCount;                 // Количество вершин
    vector<Edge> edges;              // Список существующих рёбер

public:
    explicit Graph(int vertices) : vertexCount(vertices) {}

    int getVertexCount() const {
        return vertexCount;
    }

    const vector<Edge>& getEdges() const {
        return edges;
    }

    // Добавление одного ребра в неориентированный граф.
    void addEdge(int from, int to, int weight) {
        if (from < 0 || from >= vertexCount ||
            to < 0 || to >= vertexCount || from == to) {
            return;                  // Не добавляем некорректное ребро
        }

        edges.push_back({ from, to, weight });
    }

    // Формирование списка смежности из списка рёбер.
    vector<vector<pair<int, int>>> buildAdjacencyList() const {
        vector<vector<pair<int, int>>> adjacency(vertexCount);

        for (const Edge& edge : edges) {
            adjacency[edge.from].push_back({ edge.to, edge.weight });
            adjacency[edge.to].push_back({ edge.from, edge.weight });
        }

        return adjacency;
    }

    // Поиск компонент связности обходом в глубину.
    vector<vector<int>> findComponents() const {
        vector<vector<pair<int, int>>> adjacency = buildAdjacencyList();
        vector<bool> visited(vertexCount, false);
        vector<vector<int>> components;

        for (int start = 0; start < vertexCount; ++start) {
            if (visited[start]) {
                continue;             // Вершина уже входит в найденную компоненту
            }

            vector<int> component;
            vector<int> stack;
            stack.push_back(start);
            visited[start] = true;

            while (!stack.empty()) {
                int current = stack.back();
                stack.pop_back();
                component.push_back(current);

                for (const auto& neighbor : adjacency[current]) {
                    int next = neighbor.first;

                    if (!visited[next]) {
                        visited[next] = true;
                        stack.push_back(next);
                    }
                }
            }

            components.push_back(component);
        }

        return components;
    }

    // Алгоритм Прима без priority_queue.
    // На каждом шаге просматриваем все вершины, чтобы выбрать
    // минимальное ребро, соединяющее построенный лес с новой вершиной.
    // Для разреженного графа используется список смежности.
    MSTResult primMST() const {
        vector<vector<pair<int, int>>> adjacency = buildAdjacencyList();
        vector<bool> inMST(vertexCount, false);
        vector<int> minEdge(vertexCount, 1000000000);
        vector<int> parent(vertexCount, -1);

        MSTResult result;

        // Запускаем Прима отдельно для каждой компоненты,
        // чтобы корректно обработать несвязный граф.
        for (int start = 0; start < vertexCount; ++start) {
            if (inMST[start]) {
                continue;
            }

            minEdge[start] = 0;

            for (int step = 0; step < vertexCount; ++step) {
                int current = -1;

                // Линейно ищем ещё не включённую вершину с минимальным ключом.
                for (int vertex = 0; vertex < vertexCount; ++vertex) {
                    if (!inMST[vertex] &&
                        (current == -1 || minEdge[vertex] < minEdge[current])) {
                        current = vertex;
                    }
                }

                // Если подходящей вершины нет, текущая компонента закончена.
                if (current == -1 || minEdge[current] == 1000000000) {
                    break;
                }

                inMST[current] = true;

                // Для всех вершин, кроме корней компонент,
                // сохраняем ребро, по которому вершина включена в остов.
                if (parent[current] != -1) {
                    result.edges.push_back(
                        { parent[current], current, minEdge[current] }
                    );
                    result.totalWeight += minEdge[current];
                }

                // Обновляем минимальные веса перехода к соседям.
                for (const auto& neighbor : adjacency[current]) {
                    int next = neighbor.first;
                    int weight = neighbor.second;

                    if (!inMST[next] && weight < minEdge[next]) {
                        minEdge[next] = weight;
                        parent[next] = current;
                    }
                }
            }
        }

        result.components = findComponents();
        return result;
    }

    // Алгоритм Краскала с простой сортировкой рёбер.
    // Для проверки циклов используется массив componentId,
    // а не структура DSU: при объединении компонент все метки
    // одной компоненты заменяются меткой другой.
    MSTResult kruskalMST() const {
        vector<Edge> sortedEdges = edges;

        // Сортируем рёбра по возрастанию веса.
        sort(sortedEdges.begin(), sortedEdges.end(),
            [](const Edge& first, const Edge& second) {
                return first.weight < second.weight;
            });

        vector<int> componentId(vertexCount);

        // Изначально каждая вершина образует отдельную компоненту.
        for (int vertex = 0; vertex < vertexCount; ++vertex) {
            componentId[vertex] = vertex;
        }

        MSTResult result;

        for (const Edge& edge : sortedEdges) {
            int firstComponent = componentId[edge.from];
            int secondComponent = componentId[edge.to];

            // Если метки разные, ребро не создаёт цикл.
            if (firstComponent != secondComponent) {
                result.edges.push_back(edge);
                result.totalWeight += edge.weight;

                // Объединяем компоненты простой заменой меток.
                for (int vertex = 0; vertex < vertexCount; ++vertex) {
                    if (componentId[vertex] == secondComponent) {
                        componentId[vertex] = firstComponent;
                    }
                }
            }
        }

        result.components = findComponents();
        return result;
    }
};

// Вывод списка выбранных рёбер и общей стоимости.
void printMST(const string& algorithmName, const MSTResult& result,
    int vertexCount) {
    cout << "\n" << algorithmName << "\n";
    cout << "Рёбра минимального остовного леса:\n";

    if (result.edges.empty()) {
        cout << "Рёбер нет.\n";
    }

    for (const Edge& edge : result.edges) {
        cout << "  " << edge.from << " - " << edge.to
            << " (вес: " << edge.weight << ")\n";
    }

    cout << "Общий вес: " << result.totalWeight << "\n";
    cout << "Количество компонент связности: "
        << result.components.size() << "\n";

    if (result.components.size() == 1 && vertexCount > 0) {
        cout << "Граф связный: построено минимальное остовное дерево.\n";
    }
    else {
        cout << "Граф несвязный: построен минимальный остовный лес.\n";
        cout << "Компоненты связности:\n";

        for (size_t i = 0; i < result.components.size(); ++i) {
            cout << "  Компонента " << i + 1 << ": ";

            for (int vertex : result.components[i]) {
                cout << vertex << " ";
            }

            cout << "\n";
        }
    }
}

// Создание разреженного связного графа для измерения времени.
// Сначала добавляется цепочка, чтобы граф гарантированно был связным,
// затем добавляются дополнительные случайные рёбра.
Graph generateSparseGraph(int vertices) {
    Graph graph(vertices);
    mt19937 generator(42);
    uniform_int_distribution<int> weightDistribution(1, 100);

    // Цепочка соединяет все вершины.
    for (int vertex = 1; vertex < vertices; ++vertex) {
        graph.addEdge(vertex - 1, vertex, weightDistribution(generator));
    }

    // Добавляем небольшое число рёбер, сохраняя граф разреженным.
    int extraEdges = vertices;
    uniform_int_distribution<int> vertexDistribution(0, vertices - 1);

    for (int i = 0; i < extraEdges; ++i) {
        int first = vertexDistribution(generator);
        int second = vertexDistribution(generator);

        if (first != second) {
            graph.addEdge(first, second, weightDistribution(generator));
        }
    }

    return graph;
}

// Сравнение времени работы алгоритмов на разреженных графах.
void comparePerformance() {
    const vector<int> sizes = { 10, 20, 50, 100 };

    cout << "\n===== Сравнение производительности =====\n";
    cout << left << setw(15) << "Вершины"
        << setw(20) << "Прим (мкс)"
        << setw(20) << "Краскал (мкс)" << "\n";

    for (int vertices : sizes) {
        Graph graph = generateSparseGraph(vertices);

        auto startPrim = chrono::high_resolution_clock::now();
        MSTResult primResult = graph.primMST();
        auto endPrim = chrono::high_resolution_clock::now();

        auto startKruskal = chrono::high_resolution_clock::now();
        MSTResult kruskalResult = graph.kruskalMST();
        auto endKruskal = chrono::high_resolution_clock::now();

        auto primTime = chrono::duration_cast<chrono::microseconds>(
            endPrim - startPrim).count();

        auto kruskalTime = chrono::duration_cast<chrono::microseconds>(
            endKruskal - startKruskal).count();

        // Для корректного сравнения веса результатов должны совпадать.
        cout << left << setw(15) << vertices
            << setw(20) << primTime
            << setw(20) << kruskalTime << "\n";

        if (primResult.totalWeight != kruskalResult.totalWeight) {
            cout << "Ошибка: алгоритмы получили разные веса!\n";
        }
    }
}

// Практическая задача: прокладка дорог между городами.
void solveRoadNetwork() {
    cout << "\n===== Практическая задача: прокладка дорог =====\n";

    // Названия вершин соответствуют городам A, B, C, D, E, F.
    const vector<string> cities = { "A", "B", "C", "D", "E", "F" };

    Graph roads(6);
    roads.addEdge(0, 1, 4); // A-B
    roads.addEdge(0, 2, 3); // A-C
    roads.addEdge(1, 2, 2); // B-C
    roads.addEdge(1, 3, 2); // B-D
    roads.addEdge(2, 4, 3); // C-E
    roads.addEdge(3, 4, 5); // D-E
    roads.addEdge(4, 5, 5); // E-F

    MSTResult result = roads.kruskalMST();

    cout << "Дороги для строительства:\n";
    for (const Edge& edge : result.edges) {
        cout << "  " << cities[edge.from] << "-"
            << cities[edge.to] << " (" << edge.weight << ")\n";
    }

    cout << "Минимальная стоимость: " << result.totalWeight << "\n";
}

// Проверка обработки несвязного графа.
void demonstrateDisconnectedGraph() {
    cout << "\n===== Проверка несвязного графа =====\n";

    Graph graph(6);
    graph.addEdge(0, 1, 4);
    graph.addEdge(1, 2, 2);
    graph.addEdge(3, 4, 5);
    // Вершина 5 изолирована и образует отдельную компоненту.

    MSTResult result = graph.kruskalMST();
    printMST("Краскал для несвязного графа", result, graph.getVertexCount());
}

int main() {
    setlocale(LC_ALL, "Russian");

    cout << "===== Лабораторная работа №13 =====\n";
    cout << "Вариант 5: разреженный граф\n";

    // Небольшой разреженный граф для демонстрации двух алгоритмов.
    Graph graph(6);
    graph.addEdge(0, 1, 4);
    graph.addEdge(0, 2, 3);
    graph.addEdge(1, 2, 2);
    graph.addEdge(1, 3, 2);
    graph.addEdge(2, 4, 3);
    graph.addEdge(3, 4, 5);
    graph.addEdge(4, 5, 5);

    MSTResult primResult = graph.primMST();
    MSTResult kruskalResult = graph.kruskalMST();

    printMST("Алгоритм Прима (O(V^2))", primResult, graph.getVertexCount());
    printMST("Алгоритм Краскала (простая сортировка)", kruskalResult,
        graph.getVertexCount());

    cout << "\nПроверка совпадения результатов:\n";
    if (primResult.totalWeight == kruskalResult.totalWeight) {
        cout << "Общий вес MST совпадает: "
            << primResult.totalWeight << "\n";
    }
    else {
        cout << "Результаты алгоритмов не совпадают.\n";
    }

    solveRoadNetwork();
    demonstrateDisconnectedGraph();
    comparePerformance();

    return 0;
}
