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

void borrowFromPrev(Node* x, int idx) {
    Node* child = x->children[idx];
    Node* sibling = x->children[idx - 1];

    if (child->leaf) {      // случай 1: работаем с листьями
        for (int i = child->keyCount; i > 0; --i)   // сдвигаем ключи ребёнка вправо, чтобы освободить место keys[0]
            child->keys[i] = child->keys[i - 1];
        child->keys[0] = sibling->keys[sibling->keyCount - 1];  // забираем последний ключ соседа
        child->keyCount++;
        sibling->keyCount--;

        x->keys[idx - 1] = child->keys[0];      // обновляем разделитель в родителе
    } else {                // случай 2: работаем с внутренними узлами
        for (int i = child->keyCount; i > 0; --i)       // сдвигаем ключи ребёнка вправо
            child->keys[i] = child->keys[i - 1];
        for (int i = child->keyCount + 1; i > 0; --i)   // сдвигаем детей ребёнка вправо
            child->children[i] = child->children[i - 1];

        child->keys[0] = x->keys[idx - 1];      // разделитель из родителя спускается в ребёнка
        child->children[0] = sibling->children[sibling->keyCount];  // крайний правый ребёнок соседа переезжает к нам
        child->keyCount++;      // у ребёнка +1 ключ

        x->keys[idx - 1] = sibling->keys[sibling->keyCount - 1]; // ключ соседа поднимается в родителя
        sibling->keyCount--;    // у соседа -1 ключ
    }
    operationCounts.redistributions++;; // увеличиваем счётчик перераспределений
}

void borrowFromNext(Node* x, int idx) {
    Node* child = x->children[idx];
    Node* sibling = x->children[idx + 1];

    if (child->leaf) {      // случай 1: работаем с листьями
        child->keys[child->keyCount] = sibling->keys[0]; // забираем первый ключ правого соседа
        child->keyCount++;
        for (int i = 0; i < sibling->keyCount - 1; ++i) // сдвигаем оставшиеся ключи соседа влево
            sibling->keys[i] = sibling->keys[i + 1];
        sibling->keyCount--;

        x->keys[idx] = sibling->keys[0];    // обновляем разделитель в родителе
    } else {        // случай 2: внутренние узлы
        child->keys[child->keyCount] = x->keys[idx];    // разделитель из родителя спускается в ребёнка
        child->children[child->keyCount + 1] = sibling->children[0];    // крайний левый ребёнок соседа переезжает к нам
        child->keyCount++;

        x->keys[idx] = sibling->keys[0];    // ключ соседа поднимается в родителя
        for (int i = 0; i < sibling->keyCount - 1; ++i) // сдвигаем ключи соседа влево
            sibling->keys[i] = sibling->keys[i + 1];
        for (int i = 0; i < sibling->keyCount; ++i)     // сдвигаем детей соседа влево
            sibling->children[i] = sibling->children[i + 1];
        sibling->keyCount--;
    }
    operationCounts.redistributions++;  // увеличиваем счётчик перераспределений
}

void merge(Node* x, int idx) {
    Node* left  = x->children[idx];     // левый узел — в него вливаем
    Node* right = x->children[idx + 1]; // правый узел — будет удалён

    if (left->leaf) {   // случай 1: сливаем листья
        for (int i = 0; i < right->keyCount; ++i)   // перекладываем ключи правого в конец левого
            left->keys[left->keyCount + i] = right->keys[i];
        left->keyCount += right->keyCount;      // обновляем число ключей

        left->next = right->next;       // перестраиваем список листьев
        if (right->next) right->next->prev = left; // следующий лист теперь ссылается на левый
    } else {            // случай 2: сливаем внутренние узлы
        left->keys[left->keyCount] = x->keys[idx];  // разделитель из родителя спускается в левый
        left->keyCount++;   // +1 ключ за счёт разделителя

        for (int i = 0; i < right->keyCount; ++i)   // перекладываем ключи правого
            left->keys[left->keyCount + i] = right->keys[i];
        for (int i = 0; i <= right->keyCount; ++i)  // перекладываем детей правого
            left->children[left->keyCount + i] = right->children[i];
        left->keyCount += right->keyCount;      // обновляем число ключей
    }

    for (int i = idx; i < x->keyCount - 1; ++i) // сдвигаем ключи родителя влево, удаляя разделитель x->keys[idx]
        x->keys[i] = x->keys[i + 1];
    for (int i = idx + 1; i < x->keyCount; ++i) // сдвигаем детей родителя влево
        x->children[i] = x->children[i + 1];
    x->keyCount--;

    delete right;   // освобождаем память правого узла
    operationCounts.merges++;   // увеличиваем счётчик слияний
}

void fixChild(Node* x, int idx) {
    Node* child = x->children[idx];     // проверяемый ребёнок
    const int minKeys = child->leaf ? kMinLeafKeys : kMinInternalKeys;
    if (child->keyCount >= minKeys) return; // ключей достаточно — выходим

    if (idx > 0){
        Node* leftSib = x->children[idx - 1];
        const int sibMin = leftSib->leaf ? kMinLeafKeys : kMinInternalKeys;
        if (leftSib->keyCount > sibMin) {   // левый сосед может дать ключ
            borrowFromPrev(x, idx);     // одалживаем у левого
            return;
    }}
    if (idx < x->keyCount){
        Node* rightSib = x->children[idx + 1];
        const int sibMin = rightSib->leaf ? kMinLeafKeys : kMinInternalKeys;
        if (rightSib->keyCount > sibMin) {  // правый сосед может дать ключ
            borrowFromNext(x, idx);     // одалживаем у правого
            return;
    }}
    if (idx > 0) {
        merge(x, idx - 1);  // сливаем с левым
    } else {
        merge(x, idx);      // сливаем с правым
    }
}

Node* removeRec(Node* x, int key, bool& removed) {
    if (x->leaf) {
        int i = 0;
        while (i < x->keyCount && x->keys[i] < key) ++i;    // индекс первого ключа >= key
        if (i < x->keyCount && x->keys[i] == key) {         // нашли точное совпадение
            for (int j = i; j < x->keyCount - 1; ++j)       // сдвигаем ключи влево, закрывая «дыру» от удаляемого
                x->keys[j] = x->keys[j + 1];
            x->keyCount--;
            removed = true; // помечаем что удаление состоялось
        }
        return x; // возвращаем лист
    }

    int idx = 0;
    while (idx < x->keyCount && key >= x->keys[idx]) ++idx; // индекс нужного ребёнка

    x->children[idx] = removeRec(x->children[idx], key, removed);   // рекурсивный спуск

    if (removed) {  // восстановление если ключ был удалён
        if (idx > 0 && x->children[idx]->keyCount > 0) {
            Node* minNode = x->children[idx];       // ищем актуальный минимум
            while (!minNode->leaf) minNode = minNode->children[0]; // в правом поддереве
            x->keys[idx - 1] = minNode->keys[0];     // обновляем разделитель
        }
        fixChild(x, idx);   // восстанавливаем баланс
    }
    return x;   // возвращаем текущий узел родителю
}

Node* remove(Node* root, int key) {
    if (!root) return nullptr;  // пустое дерево - удалять нечего

    bool removed = false;   // bool - был ли ключ реально удалён
    root = removeRec(root, key, removed);   // запускаем рекурсивное удаление

    if (!root->leaf && root->keyCount == 0) {   // внутренний корень остался без ключей
        Node* old = root;   // запоминаем старый корень
        root = root->children[0];   // новый корень - единственный ребёнок
        delete old; // освобождаем старый корень
    }
    return root;    // возвращаем корень
}

void splitChild(Node* parent, int i) {
    Node* full  = parent->children[i];
    Node* right = new Node(full->leaf);
    Node::splits++;

    if (full->leaf) {
        // ЛИСТ: средний ключ КОПИРУЕТСЯ наверх (остаётся в правом листе)
        int mid = T - 1;
        right->n = full->n - mid;                 // = T
        for (int j = 0; j < right->n; ++j)
            right->keys[j] = full->keys[mid + j];
        full->n = mid;                            // = T-1

        // вставка разделителя в parent
        for (int j = parent->n; j > i; --j)
            parent->keys[j] = parent->keys[j - 1];
        parent->keys[i] = right->keys[0];

        // вставка указателя на right
        for (int j = parent->n + 1; j > i + 1; --j)
            parent->children[j] = parent->children[j - 1];
        parent->children[i + 1] = right;
        parent->n++;

        // связывание листьев в список
        right->next = full->next;
        right->prev = full;
        if (full->next) full->next->prev = right;
        full->next = right;
    } else {
        // ВНУТРЕННИЙ: средний ключ ПОДНИМАЕТСЯ (удаляется из детей)
        int mid   = T - 1;
        int upKey = full->keys[mid];

        right->n = full->n - mid - 1;             // = T-1
        for (int j = 0; j < right->n; ++j)
            right->keys[j] = full->keys[mid + 1 + j];
        for (int j = 0; j <= right->n; ++j)
            right->children[j] = full->children[mid + 1 + j];
        full->n = mid;                            // = T-1

        for (int j = parent->n; j > i; --j)
            parent->keys[j] = parent->keys[j - 1];
        parent->keys[i] = upKey;

        for (int j = parent->n + 1; j > i + 1; --j)
            parent->children[j] = parent->children[j - 1];
        parent->children[i + 1] = right;
        parent->n++;
    }
}

// Вставка в неполный узел (спуск с упреждающим расщеплением)
Node* insertNonFull(Node* root, int key) {
    if (root->leaf) {
        int pos = root->n;
        while (pos > 0 && root->keys[pos - 1] > key) {
            root->keys[pos] = root->keys[pos - 1];
            --pos;
        }
        root->keys[pos] = key;
        root->n++;
        return root;
    }

    int i = 0;
    while (i < root->n && key >= root->keys[i]) ++i;

    if (root->children[i]->n == 2*T - 1) {
        splitChild(root, i);
        if (key >= root->keys[i]) ++i;
    }
    return insertNonFull(root->children[i], key);
}

// Публичная вставка
Node* insert(Node* root, int key) {
    if (!root) {
        root = new Node(true);
        root->keys[0] = key;
        root->n = 1;
        return root;
    }

    if (root->n == 2*T - 1) {
        Node* newRoot = new Node(false);
        newRoot->children[0] = root;
        splitChild(newRoot, 0);
        int i = (key >= newRoot->keys[0]) ? 1 : 0;
        insertNonFull(newRoot->children[i], key);
        return newRoot;
    }

    insertNonFull(root, key);
    return root;
}
