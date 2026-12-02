#pragma once

#include <array>
#include <cstddef>
#include <vector>

constexpr int kMinDegree = 3;
constexpr int kMaxKeys = 2 * kMinDegree - 1;
constexpr int kMaxChildren = kMaxKeys + 1;
constexpr int kMinInternalKeys = kMinDegree - 1;
constexpr int kMinLeafKeys = (kMaxKeys + 1) / 2;

struct Node {
    explicit Node(bool isLeaf) : leaf(isLeaf) {}
    bool leaf;
    int keyCount = 0;
    // Дополнительные слоты вмещают временное переполнение перед разделением.
    std::array<int, kMaxKeys + 1> keys{};
    std::array<Node*, kMaxChildren + 1> children{};
    //Только листовые узлы используют эти связи, не подразумевающие владения.
    Node* next = nullptr;
    Node* prev = nullptr;
};

// На корень не распространяется требование о минимальной заполненности, действующее для некорневых узлов.
// Нулевой корень - пустое дерево.
Node* insert(Node* root, int key);  // Дублирующиеся ключи игнорируются.
Node* remove(Node* root, int key);  // Отсутствие ключа не изменяет дерево.
Node* find(Node* root, int key);    // Возвращает соответствующий узел или nullptr.

// Возвращает ключи в порядке возрастания, включая обе конечные точки.
std::vector<int> rangeQuery(const Node* root, int low, int high);

struct OperationCounts {
    std::size_t splits = 0;
    std::size_t merges = 0;
    std::size_t redistributions = 0;
};

// Увеличение значение один раз при каждом разделении, слиянии или перемещении между родственными элементами.
// Значение сбрасывается перед каждым отдельным запуском.
extern OperationCounts operationCounts;
void resetStats();

struct TreeStats {
    int height = 0;  // Измеряется в уровнях. Пустое дерево имеет высоту 0.
    std::size_t nodeCount = 0;
    OperationCounts operations{};
    void printStats() const;
};

TreeStats getStats(const Node* root);
void printStats(const Node* root);
void clear(Node*& root);

void borrowFromPrev(Node* x, int idx);
void borrowFromNext(Node* x, int idx);
void merge(Node* x, int idx);
void fixChild(Node* x, int idx);
Node* removeRec(Node* x, int key, bool& removed);
Node* remove(Node* root, int key);
void splitChild(Node* parent, int i);
Node* insertNonFull(Node* root, int key);
Node* insert(Node* root, int key)
