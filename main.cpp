#include "b_tree.h"
#include <iostream>
#include <set>
#include <vector>
#include <cassert>
#include <random>
#include <algorithm>

void section(const char* name) {
    std::cout << "\n=== " << name << " ===\n";
}

// Вспомогательная функция для сверки rangeQuery со std::set
void checkRange(const Node* root, const std::set<int>& stdSet, int lo, int hi) {
    auto bTreeRes = rangeQuery(root, lo, hi);
    std::vector<int> stdRes;
    for (int k : stdSet) {
        if (k >= lo && k <= hi) stdRes.push_back(k);
    }
    assert(bTreeRes == stdRes && "rangeQuery mismatch with std::set!");
}

int main() {
    std::cout << "B+ Tree Tests\n";

    //1. Тест на пустом дереве
    section("Empty tree");
    Node* tree = nullptr;
    assert(find(tree, 10) == nullptr);
    assert(rangeQuery(tree, 1, 100).empty());
    printStats(tree);

    //2. Тест find (попадание и промах)
    section("Find test");
    //компилировать когда будут готовы insert и remove 
    
    tree = insert(tree, 10);
    tree = insert(tree, 20);
    tree = insert(tree, 5);
    tree = insert(tree, 15);
    tree = insert(tree, 25);

    assert(find(tree, 10) != nullptr);
    assert(find(tree, 20) != nullptr);
    assert(find(tree, 99) == nullptr);
    std::cout << "Find tests passed!\n";
    

    //3. Тест rangeQuery с пересечением листьев
    section("RangeQuery test");
    
    checkRange(tree, {5, 10, 15, 20, 25}, 5, 15);   // Границы внутри
    checkRange(tree, {5, 10, 15, 20, 25}, 0, 100);  // Весь диапазон
    checkRange(tree, {5, 10, 15, 20, 25}, 10, 20);  // Между ключами
    checkRange(tree, {5, 10, 15, 20, 25}, 99, 100); // Промах
    std::cout << "RangeQuery tests passed!\n";
    

    // 4. Сверка со std::set на Random
    section("Random test vs std::set");
    
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(0, 1000);
    std::set<int> stdSet;
    for (int i = 0; i < 100; ++i) {
        int key = dist(rng);
        stdSet.insert(key);
        tree = insert(tree, key);
    }
    // Проверяем find для всех ключей из set
    for (int k : stdSet) assert(find(tree, k) != nullptr);
    // Проверяем rangeQuery
    checkRange(tree, stdSet, 200, 800);
    printStats(tree);
    std::cout << "Random test passed!\n";
    
    
    //5. Sorted и Hotspot (заготовки)
    section("Sorted / Hotspot tests");
    
    clear(tree);
    std::set<int> sortedSet;
    for (int i = 0; i < 100; ++i) {
        sortedSet.insert(i);
        tree = insert(tree, i);
    }
    checkRange(tree, sortedSet, 10, 90);
    std::cout << "Sorted test passed!\n";
    

    clear(tree);
    std::cout << "\n=== All tests finished ===\n";
    return 0;
}