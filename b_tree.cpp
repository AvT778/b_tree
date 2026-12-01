#include "b_tree.h"

#include <iostream>

OperationCounts operationCounts{};

namespace {
  void measure(const Node* node, int level, TreeStats& stats) {
      ++stats.nodeCount;
      if (level > stats.height) stats.height = level;
      if (!node->leaf) {
          for (int i = 0; i <= node->keyCount; ++i) measure(node->children[i], level + 1, stats);
      }
  }
}

void resetStats() {
    operationCounts = {};
}

TreeStats getStats(const Node* root) {
    TreeStats stats{};
    stats.operations = operationCounts;
    if (root != nullptr) measure(root, 1, stats);
    return stats;
}

void TreeStats::printStats() const {
    std::cout << "Height: " << height << '\n'
              << "Nodes: " << nodeCount << '\n'
              << "Splits: " << operations.splits << '\n'
              << "Merges: " << operations.merges << '\n'
              << "Redistributions: " << operations.redistributions << '\n';
}

void printStats(const Node* root) {
    getStats(root).printStats();
}

void clear(Node*& root) {
    if (root == nullptr) return;
    if (!root->leaf) {
        for (int i = 0; i <= root->keyCount; ++i) clear(root->children[i]);
    }
    delete root;
    root = nullptr;
}



Node* find(Node* root, int key) {
    if (root == nullptr) return nullptr;

    Node* current = root;
    // Спускаемся до листа
    while (!current->leaf) {
        int i = 0;
        // Ищем первого ребенка, ключ которого больше key
        while (i < current->keyCount && key >= current->keys[i]) {
            ++i;
        }
        current = current->children[i];
    }

    // Мы в листе. Ищем ключ
    for (int i = 0; i < current->keyCount; ++i) {
        if (current->keys[i] == key) {
            return current; // Возвращаем узел, где найден ключ
        }
    }
    return nullptr; // Не нашли
}

std::vector<int> rangeQuery(const Node* root, int low, int high) {
    std::vector<int> result;
    if (root == nullptr) return result;

    const Node* current = root;
    // 1. Спускаемся до листа, где может начаться low
    while (!current->leaf) {
        int i = 0;
        while (i < current->keyCount && low >= current->keys[i]) {
            ++i;
        }
        current = current->children[i];
    }

    // 2. Идем по листьям через next
    while (current != nullptr) {
        for (int i = 0; i < current->keyCount; ++i) {
            int k = current->keys[i];
            if (k >= low && k <= high) {
                result.push_back(k);
            }
            if (k > high) {
                return result; // Дальше искать нет смысла
            }
        }
        current = current->next; // Переход к следующему листу
    }
    return result;
}
