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
