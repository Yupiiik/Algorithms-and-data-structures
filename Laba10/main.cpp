#include <iostream>
#include <algorithm>
#include <string>
#include <vector>
#include <chrono>
#include <random>
#include <iomanip>
#include <stdexcept>

using namespace std;

// ============================ AVL-дерево ============================
struct AVLNode {
    int key, height;
    AVLNode *left, *right;
    explicit AVLNode(int value) : key(value), height(1), left(nullptr), right(nullptr) {}
};

class AVLTree {
    AVLNode* root = nullptr;
    int h(AVLNode* n) const { return n ? n->height : 0; }
    int bf(AVLNode* n) const { return h(n->left) - h(n->right); }
    void update(AVLNode* n) { n->height = 1 + max(h(n->left), h(n->right)); }
    AVLNode* rotateRight(AVLNode* y) {
        AVLNode* x = y->left; AVLNode* t = x->right;
        x->right = y; y->left = t; update(y); update(x); return x;
    }
    AVLNode* rotateLeft(AVLNode* x) {
        AVLNode* y = x->right; AVLNode* t = y->left;
        y->left = x; x->right = t; update(x); update(y); return y;
    }
    AVLNode* balance(AVLNode* n) {
        if (!n) return nullptr;
        update(n);
        if (bf(n) > 1) {
            if (bf(n->left) < 0) n->left = rotateLeft(n->left); // LR
            return rotateRight(n);                              // LL
        }
        if (bf(n) < -1) {
            if (bf(n->right) > 0) n->right = rotateRight(n->right); // RL
            return rotateLeft(n);                                  // RR
        }
        return n;
    }
    AVLNode* insert(AVLNode* n, int key) {
        if (!n) return new AVLNode(key);
        if (key < n->key) n->left = insert(n->left, key);
        else if (key > n->key) n->right = insert(n->right, key);
        else return n;
        return balance(n);
    }
    AVLNode* minNode(AVLNode* n) { while (n->left) n = n->left; return n; }
    AVLNode* erase(AVLNode* n, int key) {
        if (!n) return nullptr;
        if (key < n->key) n->left = erase(n->left, key);
        else if (key > n->key) n->right = erase(n->right, key);
        else {
            if (!n->left || !n->right) {
                AVLNode* child = n->left ? n->left : n->right;
                delete n;
                return child; // удаление узла с одним или нулём потомков
            }
            AVLNode* successor = minNode(n->right);
            n->key = successor->key;
            n->right = erase(n->right, successor->key);
        }
        return balance(n);
    }
    bool contains(AVLNode* n, int key) const {
        while (n) { if (key == n->key) return true; n = key < n->key ? n->left : n->right; }
        return false;
    }
    void destroy(AVLNode* n) { if (n) { destroy(n->left); destroy(n->right); delete n; } }
    void print(AVLNode* n, int depth) const {
        if (!n) return;
        print(n->right, depth + 1);
        cout << string(depth * 4, ' ') << n->key << " (h=" << n->height << ", bf=" << bf(n) << ")\n";
        print(n->left, depth + 1);
    }
public:
    ~AVLTree() { destroy(root); }
    void insert(int key) { root = insert(root, key); }
    void erase(int key) { root = erase(root, key); }
    bool search(int key) const { return contains(root, key); }
    void print() const { print(root, 0); }
};

// ============================ Обычное BST ============================
struct BSTNode {
    int key; BSTNode *left, *right;
    explicit BSTNode(int v) : key(v), left(nullptr), right(nullptr) {}
};
class BSTree {
    BSTNode* root = nullptr;
    void destroy(BSTNode* n) { if (n) { destroy(n->left); destroy(n->right); delete n; } }
public:
    ~BSTree() { destroy(root); }
    void insert(int key) {
        BSTNode** cur = &root;
        while (*cur) { if (key == (*cur)->key) return; cur = key < (*cur)->key ? &(*cur)->left : &(*cur)->right; }
        *cur = new BSTNode(key);
    }
    bool search(int key) const {
        BSTNode* n = root;
        while (n) { if (key == n->key) return true; n = key < n->key ? n->left : n->right; }
        return false;
    }
};

// ============================ Префиксное дерево Trie ============================
class Trie {
    struct Node { Node* child[26]{}; bool end = false; };
    Node* root = new Node();
    size_t words = 0;
    static int indexOf(char c) {
        if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
        if (c < 'a' || c > 'z') throw invalid_argument("Trie поддерживает только латинские буквы a-z");
        return c - 'a';
    }
    void destroy(Node* n) { if (n) { for (Node* c : n->child) destroy(c); delete n; } }
    bool erase(Node* n, const string& word, size_t pos) {
        if (pos == word.size()) {
            if (!n->end) return false;
            n->end = false; --words;
        } else {
            int i = indexOf(word[pos]);
            if (!n->child[i] || !erase(n->child[i], word, pos + 1)) return false;
            Node* c = n->child[i];
            bool empty = !c->end;
            for (Node* p : c->child) if (p) { empty = false; break; }
            if (empty) { delete c; n->child[i] = nullptr; }
        }
        return true;
    }
public:
    ~Trie() { destroy(root); }
    void insert(const string& word) {
        if (word.empty()) throw invalid_argument("Пустое слово не поддерживается");
        Node* n = root;
        for (char c : word) { int i = indexOf(c); if (!n->child[i]) n->child[i] = new Node(); n = n->child[i]; }
        if (!n->end) { n->end = true; ++words; }
    }
    bool search(const string& word) const {
        Node* n = root;
        for (char c : word) { int i = indexOf(c); if (!n->child[i]) return false; n = n->child[i]; }
        return n->end;
    }
    bool erase(const string& word) { return erase(root, word, 0); }
    size_t countWords() const { return words; }
};

// Измеряется время вставки и поиска; данные для BST/AVL — целые числа,
// для Trie — строки, полученные из тех же чисел.
template<class Tree>
pair<double,double> benchmarkTree(const vector<int>& values, const vector<int>& queries) {
    Tree tree;
    auto t1 = chrono::steady_clock::now();
    for (int x : values) tree.insert(x);
    auto t2 = chrono::steady_clock::now();
    volatile int found = 0;
    for (int x : queries) found += tree.search(x) ? 1 : 0;
    auto t3 = chrono::steady_clock::now();
    (void)found;
    return {chrono::duration<double, milli>(t2-t1).count(), chrono::duration<double, milli>(t3-t2).count()};
}
string asWord(int x) {
    // Кодирование числа последовательностью букв a-z, чтобы Trie оставался буквенным.
    string result; do { result.push_back(char('a' + x % 26)); x /= 26; } while (x > 0);
    reverse(result.begin(), result.end()); return result;
}
pair<double,double> benchmarkTrie(const vector<int>& values, const vector<int>& queries) {
    Trie trie;
    auto t1 = chrono::steady_clock::now();
    for (int x : values) trie.insert(asWord(x));
    auto t2 = chrono::steady_clock::now();
    volatile int found = 0;
    for (int x : queries) found += trie.search(asWord(x)) ? 1 : 0;
    auto t3 = chrono::steady_clock::now();
    (void)found;
    return {chrono::duration<double, milli>(t2-t1).count(), chrono::duration<double, milli>(t3-t2).count()};
}

void runBenchmarks() {
    mt19937 rng(42);
    cout << "\n=== Сравнение BST / AVL / Trie (мс) ===\n";
    cout << "N\tНабор\tСтруктура\tВставка, мс\tПоиск, мс\n";
    for (int n : {1000, 5000, 10000}) {
        vector<int> sorted(n); for (int i=0;i<n;++i) sorted[i]=i+1;
        vector<int> random = sorted; shuffle(random.begin(), random.end(), rng);
        vector<int> queries; for (int i=0;i<min(n,1000);++i) queries.push_back(sorted[(i*997)%n]);
        for (auto dataset : {pair<string,vector<int>>("случайный", random), {"отсортированный", sorted}}) {
            auto b = benchmarkTree<BSTree>(dataset.second, queries);
            auto a = benchmarkTree<AVLTree>(dataset.second, queries);
            auto t = benchmarkTrie(dataset.second, queries);
            cout << n << '\t' << dataset.first << "\tBST\t" << fixed << setprecision(3) << b.first << '\t' << b.second << '\n';
            cout << n << "\t" << dataset.first << "\tAVL\t" << a.first << '\t' << a.second << '\n';
            cout << n << "\t" << dataset.first << "\tTrie\t" << t.first << '\t' << t.second << '\n';
        }
    }
}

int main() {
    setlocale(LC_ALL, "Russian");
    cout << "Лабораторная работа №10. Вариант 5. Продвинутый уровень\n";

    cout << "\n--- AVL-дерево ---\n";
    AVLTree avl;
    for (int x : {20, 10, 30, 25}) avl.insert(x);
    cout << "Дерево после вставки 20, 10, 30, 25:\n"; avl.print();
    cout << "Поиск 25: " << (avl.search(25) ? "найден" : "не найден") << '\n';
    cout << "Удаление узла 30 (у него один потомок — 25):\n";
    avl.erase(30); avl.print();

    cout << "\n--- Trie ---\n";
    Trie trie;
    for (const string w : {"cat", "car", "cart", "dog", "door"}) trie.insert(w);
    cout << "Поиск cat: " << (trie.search("cat") ? "найдено" : "не найдено") << '\n';
    cout << "Поиск cow: " << (trie.search("cow") ? "найдено" : "не найдено") << '\n';
    cout << "Количество слов до удаления: " << trie.countWords() << '\n';
    cout << "Удаление car: " << (trie.erase("car") ? "выполнено" : "слово не найдено") << '\n';
    cout << "Количество слов после удаления: " << trie.countWords() << '\n';
    cout << "Повторный поиск car: " << (trie.search("car") ? "найдено" : "не найдено") << '\n';

    runBenchmarks();
    return 0;
}
