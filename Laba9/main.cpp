#include <iostream>
#include <random>
#include <algorithm>
using namespace std;

struct Node {
    int data;
    Node* left;
    Node* right;
    Node(int value) : data(value), left(nullptr), right(nullptr) {}
};

class BinaryTree {
private:
    Node* root;

    void preOrder(Node* n) const {
        if (!n) return;
        cout << n->data << " ";
        preOrder(n->left);
        preOrder(n->right);
    }
    void inOrder(Node* n) const {
        if (!n) return;
        inOrder(n->left);
        cout << n->data << " ";
        inOrder(n->right);
    }
    void postOrder(Node* n) const {
        if (!n) return;
        postOrder(n->left);
        postOrder(n->right);
        cout << n->data << " ";
    }
    int findMin(Node* n) const {
        if (!n) return 0;
        int result = n->data;
        if (n->left) result = min(result, findMin(n->left));
        if (n->right) result = min(result, findMin(n->right));
        return result;
    }
    void destroy(Node* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }
public:
    BinaryTree() : root(nullptr) {}
    ~BinaryTree() { destroy(root); }

    void buildSample() {
        root = new Node(10);
        root->left = new Node(5);
        root->right = new Node(15);
        root->left->left = new Node(3);
        root->left->right = new Node(7);
        root->right->right = new Node(20);
    }
    void preOrder() const { preOrder(root); cout << '\n'; }
    void inOrder() const { inOrder(root); cout << '\n'; }
    void postOrder() const { postOrder(root); cout << '\n'; }
    int minimum() const { return findMin(root); }
};

class BST {
private:
    Node* root;

    Node* insert(Node* n, int value) {
        if (!n) return new Node(value);
        if (value < n->data) n->left = insert(n->left, value);
        else if (value > n->data) n->right = insert(n->right, value);
        return n;
    }
    bool search(Node* n, int value) const {
        if (!n) return false;
        if (n->data == value) return true;
        if (value < n->data) return search(n->left, value);
        return search(n->right, value);
    }
    void inOrder(Node* n) const {
        if (!n) return;
        inOrder(n->left);
        cout << n->data << " ";
        inOrder(n->right);
    }
    Node* findMinNode(Node* n) const {
        while (n && n->left) n = n->left;
        return n;
    }
    Node* findMaxNode(Node* n) const {
        while (n && n->right) n = n->right;
        return n;
    }
    Node* remove(Node* n, int value) {
        if (!n) return nullptr;
        if (value < n->data) n->left = remove(n->left, value);
        else if (value > n->data) n->right = remove(n->right, value);
        else {
            if (!n->left) {
                Node* right = n->right;
                delete n;
                return right;
            }
            if (!n->right) {
                Node* left = n->left;
                delete n;
                return left;
            }
            Node* successor = findMinNode(n->right);
            n->data = successor->data;
            n->right = remove(n->right, successor->data);
        }
        return n;
    }
    int height(Node* n) const {
        if (!n) return 0;
        return 1 + max(height(n->left), height(n->right));
    }
    void printTree(Node* n, int level) const {
        if (!n) return;
        printTree(n->right, level + 1);
        for (int i = 0; i < level; ++i) cout << "    ";
        cout << n->data << '\n';
        printTree(n->left, level + 1);
    }
    void destroy(Node* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }
public:
    BST() : root(nullptr) {}
    ~BST() { destroy(root); }

    void insert(int value) { root = insert(root, value); }
    bool search(int value) const { return search(root, value); }
    void inOrder() const {
        if (!root) { cout << "Дерево пустое\n"; return; }
        inOrder(root);
        cout << '\n';
    }
    bool findSuccessor(int value, int& result) const {
        Node* current = root;
        Node* successor = nullptr;
        while (current) {
            if (value < current->data) {
                successor = current;
                current = current->left;
            } else {
                current = current->right;
            }
        }
        if (!successor) return false;
        result = successor->data;
        return true;
    }
    bool empty() const { return root == nullptr; }
    int minimum() const { return findMinNode(root)->data; }
    int maximum() const { return findMaxNode(root)->data; }
    int getHeight() const { return height(root); }
    void remove(int value) { root = remove(root, value); }
    void printTree() const {
        if (!root) { cout << "Дерево пустое\n"; return; }
        printTree(root, 0);
    }
};

int main() {
    setlocale(LC_ALL, "Russian");
    cout << "Лабораторная работа №9. Бинарное дерево и BST\n";
    cout << "Вариант 5, продвинутый уровень\n\n";

    BinaryTree tree;
    tree.buildSample();
    cout << "Часть 1. Бинарное дерево\n";
    cout << "Прямой обход: "; tree.preOrder();
    cout << "Симметричный обход: "; tree.inOrder();
    cout << "Обратный обход: "; tree.postOrder();
    cout << "Минимальный элемент: " << tree.minimum() << "\n\n";

    BST bst;
    random_device rd;
    mt19937 generator(rd());
    uniform_int_distribution<int> distribution(1, 99);

    cout << "Часть 2 и 3. Бинарное дерево поиска\n";
    cout << "Добавленные 20 случайных значений: ";
    for (int i = 0; i < 20; ++i) {
        int value = distribution(generator);
        cout << value << " ";
        bst.insert(value);
    }
    cout << "\nСимметричный обход (по возрастанию): ";
    bst.inOrder();
    cout << "Минимальный элемент: " << bst.minimum() << '\n';
    cout << "Максимальный элемент: " << bst.maximum() << '\n';
    cout << "Высота дерева: " << bst.getHeight() << '\n';

    int value;
    cout << "\nВведите значение для поиска: ";
    if (!(cin >> value)) { cout << "Некорректный ввод\n"; return 1; }
    cout << "Поиск " << value << ": " << (bst.search(value) ? "найден" : "не найден") << '\n';

    int successor;
    if (bst.findSuccessor(value, successor))
        cout << "Преемник " << value << ": " << successor << '\n';
    else
        cout << "Преемник для " << value << " не найден\n";

    cout << "\nВведите значение для удаления: ";
    int removeValue;
    if (!(cin >> removeValue)) { cout << "Некорректный ввод\n"; return 1; }
    if (!bst.search(removeValue)) {
        cout << "Элемент не найден, дерево не изменено\n";
    } else {
        bst.remove(removeValue);
        cout << "Дерево после удаления (вид сбоку):\n";
        bst.printTree();
        cout << "Симметричный обход после удаления: ";
        bst.inOrder();
    }
    return 0;
}
