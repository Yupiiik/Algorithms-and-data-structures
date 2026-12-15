#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <utility>

using namespace std;

// Взвешенный неориентированный граф.
// Для каждой вершины хранится список пар: {сосед, вес ребра}.
class WeightedGraph {
private:
    int vertexCount;
    vector<vector<pair<int, int>>> adjacencyList;

    // Рекурсивная часть DFS.
    void dfsRecursive(int vertex, vector<bool>& visited) const {
        visited[vertex] = true;
        cout << vertex << " ";

        // Обходим всех соседей текущей вершины.
        // Вес здесь не влияет на порядок обхода.
        for (const auto& edge : adjacencyList[vertex]) {
            int neighbor = edge.first;

            if (!visited[neighbor]) {
                dfsRecursive(neighbor, visited);
            }
        }
    }

public:
    // Создание графа с заданным количеством вершин.
    explicit WeightedGraph(int vertices)
        : vertexCount(vertices), adjacencyList(vertices) {
    }

    int getVertexCount() const {
        return vertexCount;
    }

    // Проверка корректности номера вершины.
    bool isValidVertex(int vertex) const {
        return vertex >= 0 && vertex < vertexCount;
    }

    // Добавление ребра. Для неориентированного графа запись
    // добавляется в списки смежности обеих вершин.
    // Если ребро уже существует, обновляем его вес.
    bool addEdge(int first, int second, int weight) {
        if (!isValidVertex(first) || !isValidVertex(second)) {
            return false;
        }

        auto addOrUpdate = [](vector<pair<int, int>>& neighbors,
                              int vertex, int newWeight) {
            for (auto& edge : neighbors) {
                if (edge.first == vertex) {
                    edge.second = newWeight;
                    return;
                }
            }

            neighbors.push_back({vertex, newWeight});
        };

        addOrUpdate(adjacencyList[first], second, weight);

        // Для петли достаточно одной записи.
        if (first != second) {
            addOrUpdate(adjacencyList[second], first, weight);
        }

        return true;
    }

    // Удаление ребра из обоих списков смежности.
    bool removeEdge(int first, int second) {
        if (!isValidVertex(first) || !isValidVertex(second)) {
            return false;
        }

        auto removeNeighbor = [](vector<pair<int, int>>& neighbors,
                                 int vertex) {
            auto oldSize = neighbors.size();

            neighbors.erase(
                remove_if(neighbors.begin(), neighbors.end(),
                          [vertex](const pair<int, int>& edge) {
                              return edge.first == vertex;
                          }),
                neighbors.end()
            );

            return neighbors.size() != oldSize;
        };

        bool removed = removeNeighbor(adjacencyList[first], second);

        if (first != second) {
            removeNeighbor(adjacencyList[second], first);
        }

        return removed;
    }

    // Печать списка смежности вместе с весами рёбер.
    void printGraph() const {
        if (vertexCount == 0) {
            cout << "Граф пуст." << endl;
            return;
        }

        cout << "Список смежности (сосед, вес):" << endl;

        for (int vertex = 0; vertex < vertexCount; ++vertex) {
            cout << vertex << ": ";

            if (adjacencyList[vertex].empty()) {
                cout << "нет соседей";
            } else {
                for (const auto& edge : adjacencyList[vertex]) {
                    cout << "(" << edge.first
                         << ", вес " << edge.second << ") ";
                }
            }

            cout << endl;
        }
    }

    // Рекурсивный обход в глубину.
    void DFS(int start) const {
        if (!isValidVertex(start)) {
            cout << "Ошибка: начальная вершина не существует." << endl;
            return;
        }

        vector<bool> visited(vertexCount, false);

        cout << "DFS (рекурсивный): ";
        dfsRecursive(start, visited);
        cout << endl;
    }

    // Обход в ширину с использованием очереди.
    void BFS(int start) const {
        if (!isValidVertex(start)) {
            cout << "Ошибка: начальная вершина не существует." << endl;
            return;
        }

        vector<bool> visited(vertexCount, false);
        queue<int> q;

        visited[start] = true;
        q.push(start);

        cout << "BFS: ";

        while (!q.empty()) {
            int vertex = q.front();
            q.pop();

            cout << vertex << " ";

            for (const auto& edge : adjacencyList[vertex]) {
                int neighbor = edge.first;

                if (!visited[neighbor]) {
                    visited[neighbor] = true;
                    q.push(neighbor);
                }
            }
        }

        cout << endl;
    }

    // Поиск всех компонент связности.
    // Каждая новая непосещённая вершина начинает новую компоненту.
    vector<vector<int>> findConnectedComponents() const {
        vector<vector<int>> components;
        vector<bool> visited(vertexCount, false);

        for (int start = 0; start < vertexCount; ++start) {
            if (visited[start]) {
                continue;
            }

            vector<int> component;
            queue<int> q;

            visited[start] = true;
            q.push(start);

            while (!q.empty()) {
                int vertex = q.front();
                q.pop();

                component.push_back(vertex);

                for (const auto& edge : adjacencyList[vertex]) {
                    int neighbor = edge.first;

                    if (!visited[neighbor]) {
                        visited[neighbor] = true;
                        q.push(neighbor);
                    }
                }
            }

            components.push_back(component);
        }

        return components;
    }

    // Кратчайший путь по количеству рёбер с помощью BFS.
    // Важно: BFS не учитывает веса рёбер при выборе пути.
    // Для поиска минимальной суммы весов нужен другой алгоритм.
    vector<int> shortestPathBFS(int start, int finish) const {
        vector<int> path;

        if (!isValidVertex(start) || !isValidVertex(finish)) {
            return path;
        }

        vector<bool> visited(vertexCount, false);
        vector<int> previous(vertexCount, -1);
        queue<int> q;

        visited[start] = true;
        q.push(start);

        while (!q.empty()) {
            int vertex = q.front();
            q.pop();

            if (vertex == finish) {
                break;
            }

            for (const auto& edge : adjacencyList[vertex]) {
                int neighbor = edge.first;

                if (!visited[neighbor]) {
                    visited[neighbor] = true;
                    previous[neighbor] = vertex;
                    q.push(neighbor);
                }
            }
        }

        // Если конечная вершина не была посещена, пути нет.
        if (!visited[finish]) {
            return path;
        }

        // Восстанавливаем путь от конечной вершины к начальной.
        for (int vertex = finish; vertex != -1;
             vertex = previous[vertex]) {
            path.push_back(vertex);
        }

        reverse(path.begin(), path.end());
        return path;
    }

    // Удобный вывод результата поиска пути.
    void printShortestPath(int start, int finish) const {
        if (!isValidVertex(start) || !isValidVertex(finish)) {
            cout << "Ошибка: указана несуществующая вершина." << endl;
            return;
        }

        vector<int> path = shortestPathBFS(start, finish);

        if (path.empty()) {
            cout << "Путь между вершинами " << start
                 << " и " << finish << " не существует." << endl;
            return;
        }

        cout << "Кратчайший путь по количеству рёбер от "
             << start << " до " << finish << ": ";

        for (size_t i = 0; i < path.size(); ++i) {
            cout << path[i];

            if (i + 1 < path.size()) {
                cout << " -> ";
            }
        }

        cout << " (количество рёбер: " << path.size() - 1
             << ")" << endl;
    }
};

int main() {
    // Создаём граф из 8 вершин: 0, 1, 2, 3, 4, 5, 6, 7.
    WeightedGraph graph(8);

    // Первая компонента связности.
    graph.addEdge(0, 1, 4);
    graph.addEdge(0, 2, 2);
    graph.addEdge(1, 3, 5);
    graph.addEdge(2, 3, 1);
    graph.addEdge(3, 4, 3);

    // Вторая компонента связности.
    graph.addEdge(5, 6, 7);
    graph.addEdge(6, 7, 2);

    cout << "===== Лабораторная работа №11 =====" << endl;
    cout << "Вариант 5: неориентированный взвешенный граф" << endl;
    cout << "Представление: список смежности" << endl << endl;

    cout << "===== Представление графа =====" << endl;
    graph.printGraph();

    cout << endl << "===== Обходы из вершины 0 =====" << endl;
    graph.DFS(0);
    graph.BFS(0);

    cout << endl << "===== Компоненты связности =====" << endl;
    vector<vector<int>> components = graph.findConnectedComponents();

    cout << "Количество компонент связности: "
         << components.size() << endl;

    for (size_t i = 0; i < components.size(); ++i) {
        cout << "Компонента " << i + 1 << ": ";

        for (int vertex : components[i]) {
            cout << vertex << " ";
        }

        cout << endl;
    }

    cout << endl << "===== Поиск кратчайшего пути =====" << endl;
    graph.printShortestPath(0, 4);
    graph.printShortestPath(0, 7);

    cout << endl << "===== Проверка удаления ребра =====" << endl;
    if (graph.removeEdge(0, 2)) {
        cout << "Ребро (0, 2) успешно удалено." << endl;
    } else {
        cout << "Ребро (0, 2) не найдено." << endl;
    }

    graph.printGraph();

    return 0;
}
