# Лабораторная работа № 10

## AVL-дерево. Префиксное дерево (Trie)

**Вуз** — Северо-Кавказский федеральный университет  
**Направление** — Программная инженерия, 2 курс  
**Учебный год** — 2026/2027  
**Выполнил** — Темирханов Магомед Закриевич  
**Группа** — ПИЖ-б-о-25-1  
**Вариант** — 3  
**Язык программирования** — C++17

## 1. Цель работы

Реализовать AVL-дерево и Trie, проверить повороты и операции над префиксами, сравнить AVL, обычное BST и Trie.

## 2. Постановка задачи

1. Реализовать AVL с вставкой, балансировкой и поиском. Дополнительно реализовать удаление, чтобы проверить восстановление баланса после изменения дерева.
2. Реализовать Trie со вставкой, точным поиском, проверкой префикса и выводом всех слов с заданным префиксом. Дополнительно реализовать удаление.
3. Сравнить время вставки и поиска при N = 1 000, 5 000 и 10 000 на случайном и возрастающем порядке вставки.

## 3. Теоретическая часть и идея решения

В каждом узле AVL храню высоту. Баланс — высота левого поддерева минус высота правого. Если абсолютное значение больше 1, восстанавливаю баланс одним или двумя поворотами.

В Trie путь от корня кодирует префикс. Признак `terminal` отделяет целое слово от промежуточного префикса. Для списка слов после поиска префикса обхожу всё его поддерево.

## 4. Листинг программы

### `Trees.h`

```cpp
#ifndef LAB10_TREES_H_
#define LAB10_TREES_H_

#include <algorithm>
#include <cstddef>
#include <iomanip>
#include <map>
#include <memory>
#include <ostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

template <bool Balanced>
class SearchTree {
 private:
  struct Node {
    explicit Node(std::string_view value) : key(value) {}

    std::string key;
    int height = 1;
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;
  };

  using Link = std::unique_ptr<Node>;
  Link root_;

  static int Height(const Link& node) {
    return node ? node->height : 0;
  }

  static int Factor(const Link& node) {
    return Height(node->left) - Height(node->right);
  }

  static void Update(Node& node) {
    node.height = 1 + std::max(Height(node.left), Height(node.right));
  }

  static void RotateLeft(Link& node) {
    Link pivot = std::move(node->right);
    node->right = std::move(pivot->left);
    Update(*node);
    pivot->left = std::move(node);
    Update(*pivot);
    node = std::move(pivot);
  }

  static void RotateRight(Link& node) {
    Link pivot = std::move(node->left);
    node->left = std::move(pivot->right);
    Update(*node);
    pivot->right = std::move(node);
    Update(*pivot);
    node = std::move(pivot);
  }

  static void Balance(Link& node) {
    Update(*node);
    if (Factor(node) > 1) {
      if (Factor(node->left) < 0) {
        RotateLeft(node->left);
      }
      RotateRight(node);
    } else if (Factor(node) < -1) {
      if (Factor(node->right) > 0) {
        RotateRight(node->right);
      }
      RotateLeft(node);
    }
  }

  static bool InsertAvl(Link& node, std::string_view key) {
    if (!node) {
      node = std::make_unique<Node>(key);
      return true;
    }
    const int cmp = key.compare(node->key);
    if (cmp == 0) {
      return false;
    }
    if (!InsertAvl(cmp < 0 ? node->left : node->right, key)) {
      return false;
    }
    Balance(node);
    return true;
  }

  static bool EraseAvl(Link& node, std::string_view key) {
    if (!node) {
      return false;
    }
    const int cmp = key.compare(node->key);
    if (cmp != 0) {
      if (!EraseAvl(cmp < 0 ? node->left : node->right, key)) {
        return false;
      }
    } else if (!node->left || !node->right) {
      Link old = std::move(node);
      node = old->left ? std::move(old->left) : std::move(old->right);
    } else {
      Node* next = node->right.get();
      while (next->left) {
        next = next->left.get();
      }
      // Копируем преемника, затем удаляем его из правого поддерева.
      node->key = next->key;
      EraseAvl(node->right, node->key);
    }

    if (node) {
      Balance(node);
    }
    return true;
  }

  static bool Valid(const Link& node, const std::string* low,
                    const std::string* high) {
    if (!node) {
      return true;
    }
    const int expected_height = 1 + std::max(Height(node->left),
                                           Height(node->right));
    return (!low || *low < node->key) && (!high || node->key < *high) &&
           Factor(node) >= -1 && Factor(node) <= 1 &&
           node->height == expected_height &&
           Valid(node->left, low, &node->key) &&
           Valid(node->right, &node->key, high);
  }

  static void WriteNodes(std::ostream& out, const Node* node) {
    if (!node) {
      return;
    }
    out << "  " << std::quoted(node->key) << " [label="
        << std::quoted(node->key) << " + \"\\nh=" << node->height << "\"];\n";
    for (bool left : {true, false}) {
      const auto& child = left ? node->left : node->right;
      if (child) {
        out << "  " << std::quoted(node->key) << " -> "
            << std::quoted(child->key) << " [label=\"" << (left ? "Л" : "П")
            << "\"];\n";
        WriteNodes(out, child.get());
      }
    }
  }

 public:
  ~SearchTree() {
    // Освобождаем даже вырожденное BST без рекурсии по высоте.
    while (root_) {
      if (root_->left) {
        Link left = std::move(root_->left);
        root_->left = std::move(left->right);
        left->right = std::move(root_);
        root_ = std::move(left);
      } else {
        Link old = std::move(root_);
        root_ = std::move(old->right);
      }
    }
  }

  bool insert(std::string_view key) {
    if constexpr (Balanced) {
      return InsertAvl(root_, key);
    } else {
      Link* link = &root_;
      while (*link) {
        const int cmp = key.compare((*link)->key);
        if (cmp == 0) {
          return false;
        }
        link = cmp < 0 ? &(*link)->left : &(*link)->right;
      }
      *link = std::make_unique<Node>(key);
      return true;
    }
  }

  bool contains(std::string_view key) const {
    const Node* node = root_.get();
    while (node) {
      const int cmp = key.compare(node->key);
      if (cmp == 0) {
        return true;
      }
      node = cmp < 0 ? node->left.get() : node->right.get();
    }
    return false;
  }

  bool erase(std::string_view key) {
    static_assert(Balanced, "Удаление реализовано для AVL");
    return EraseAvl(root_, key);
  }

  bool IsBalanced() const {
    static_assert(Balanced, "Проверка высот реализована для AVL");
    return Valid(root_, nullptr, nullptr);
  }

  void WriteDot(std::ostream& out) const {
    out << "digraph AVL {\n  node [shape=circle];\n";
    WriteNodes(out, root_.get());
    out << "}\n";
  }
};

class Trie {
 private:
  struct Node {
    std::map<char, std::unique_ptr<Node>> children;
    bool terminal = false;
  };

  Node root_;

  const Node* FindPrefix(std::string_view prefix) const {
    const Node* node = &root_;
    for (char c : prefix) {
      auto it = node->children.find(c);
      if (it == node->children.end()) {
        return nullptr;
      }
      node = it->second.get();
    }
    return node;
  }

  static void Collect(const Node& node, std::string& word,
                      std::vector<std::string>& result) {
    if (node.terminal) {
      result.push_back(word);
    }
    for (const auto& [letter, child] : node.children) {
      word.push_back(letter);
      Collect(*child, word, result);
      word.pop_back();
    }
  }

  static bool EraseWord(Node& node, std::string_view word) {
    if (word.empty()) {
      if (!node.terminal) {
        return false;
      }
      node.terminal = false;
      return true;
    }
    auto it = node.children.find(word.front());
    if (it == node.children.end() || !EraseWord(*it->second, word.substr(1))) {
      return false;
    }
    // Удаляем вершину только тогда, когда она больше ни одному слову не нужна.
    if (!it->second->terminal && it->second->children.empty()) {
      node.children.erase(it);
    }
    return true;
  }

  static void WriteNodes(std::ostream& out, const Node& node, int id,
                         char letter, int& next) {
    const std::string label = id == 0 ? "корень" : std::string(1, letter);
    out << "  n" << id << " [label=" << std::quoted(label)
        << (node.terminal ? ", shape=doublecircle" : "") << "];\n";
    for (const auto& [child_letter, child] : node.children) {
      int child_id = next++;
      out << "  n" << id << " -> n" << child_id << ";\n";
      WriteNodes(out, *child, child_id, child_letter, next);
    }
  }

 public:
  bool insert(std::string_view word) {
    Node* node = &root_;
    for (char letter : word) {
      auto it = node->children.find(letter);
      if (it == node->children.end()) {
        it = node->children.emplace(letter, std::make_unique<Node>()).first;
      }
      node = it->second.get();
    }
    return !std::exchange(node->terminal, true);
  }

  bool contains(std::string_view word) const {
    const Node* node = FindPrefix(word);
    return node && node->terminal;
  }

  bool StartsWith(std::string_view prefix) const {
    return FindPrefix(prefix) != nullptr;
  }

  std::vector<std::string> WordsWithPrefix(std::string_view prefix) const {
    std::vector<std::string> result;
    if (const Node* node = FindPrefix(prefix)) {
      std::string word(prefix);
      Collect(*node, word, result);
    }
    return result;
  }

  bool erase(std::string_view word) {
    return EraseWord(root_, word);
  }

  void WriteDot(std::ostream& out) const {
    out << "digraph Trie {\n  node [shape=circle];\n";
    int next = 1;
    WriteNodes(out, root_, 0, ' ', next);
    out << "}\n";
  }
};

#endif  // LAB10_TREES_H_
```

### `main.cpp`

```cpp
#include "Trees.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

struct Times {
  double insert;
  double search;
};

template <typename Tree>
Times Measure(const std::vector<std::string>& keys,
              const std::vector<std::string>& queries) {
  using Clock = std::chrono::steady_clock;
  using Micros = std::chrono::duration<double, std::micro>;
  std::array<double, 3> insertion{};
  std::array<double, 3> search{};
  for (std::size_t trial = 0; trial < insertion.size(); ++trial) {
    Tree tree;
    const auto start = Clock::now();
    for (const auto& key : keys) {
      tree.insert(key);
    }
    const auto middle = Clock::now();
    std::size_t found = 0;
    for (const auto& key : queries) {
      found += tree.contains(key);
    }
    const auto end = Clock::now();
    if (found != keys.size()) {
      throw std::logic_error("Результат поиска неверен");
    }
    insertion[trial] = Micros(middle - start).count();
    search[trial] = Micros(end - middle).count();
  }
  std::sort(insertion.begin(), insertion.end());
  std::sort(search.begin(), search.end());
  return {insertion[1], search[1]};
}

std::string MakeKey(int number) {
  std::string word(6, 'a');
  for (auto it = word.rbegin(); it != word.rend(); ++it) {
    *it += number % 26;
    number /= 26;
  }
  return word;
}

template <typename Tree>
void SaveDiagram(const Tree& tree, const char* name) {
  std::ofstream out(name);
  tree.WriteDot(out);
  out.close();
  if (!out) {
    throw std::runtime_error("Не удалось записать схему");
  }
}

int main() {
  SearchTree<true> avl;
  for (const char* key : {"30", "10", "20", "40", "50", "35"}) {
    avl.insert(key);
  }
  std::cout << "AVL: 35 найден — " << (avl.contains("35") ? "да" : "нет")
            << ", 99 найден — " << (avl.contains("99") ? "да" : "нет") << '\n';
  avl.erase("30");
  std::cout << "После удаления 30 он найден — "
            << (avl.contains("30") ? "да" : "нет")
            << ", баланс сохранён — " << (avl.IsBalanced() ? "да" : "нет")
            << '\n';
  SaveDiagram(avl, "avl.dot");

  Trie trie;
  for (const char* word : {"car", "cart", "cat", "dog"}) {
    trie.insert(word);
  }
  std::cout << "Trie: слово ca — " << (trie.contains("ca") ? "да" : "нет")
            << ", префикс ca — " << (trie.StartsWith("ca") ? "да" : "нет")
            << "\nВсе слова с префиксом ca:";
  for (const auto& word : trie.WordsWithPrefix("ca")) {
    std::cout << ' ' << word;
  }
  trie.erase("car");
  std::cout << "\nПосле удаления car: car — "
            << (trie.contains("car") ? "найдено" : "не найдено")
            << ", cart — " << (trie.contains("cart") ? "найдено" : "не найдено")
            << '\n';
  SaveDiagram(trie, "trie.dot");

  std::mt19937 generator(42);
  std::cout << "\nМедиана трёх замеров, мкс\n";
  std::cout << "Порядок | n | BST вставка | BST поиск | AVL вставка | AVL поиск"
            << " | Trie вставка | Trie поиск\n";
  std::cout << std::fixed << std::setprecision(2);
  for (int n : {1000, 5000, 10000}) {
    std::vector<std::string> keys;
    std::vector<std::string> queries;
    for (int i = 0; i < n; ++i) {
      keys.push_back(MakeKey(2 * i));
      queries.push_back(MakeKey(2 * i));
      queries.push_back(MakeKey(2 * i + 1));
    }
    std::shuffle(queries.begin(), queries.end(), generator);
    for (bool sorted : {false, true}) {
      auto input = keys;
      if (!sorted) {
        std::shuffle(input.begin(), input.end(), generator);
      }
      const Times bst = Measure<SearchTree<false>>(input, queries);
      const Times balanced = Measure<SearchTree<true>>(input, queries);
      const Times prefix = Measure<Trie>(input, queries);
      std::cout << (sorted ? "По возрастанию" : "Случайный") << " | " << n
                << " | " << bst.insert << " | " << bst.search
                << " | " << balanced.insert << " | " << balanced.search
                << " | " << prefix.insert << " | " << prefix.search << '\n';
    }
  }
  return 0;
}
```

## 5. Результаты работы

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp -o lab10
./lab10
```

![Сборка и запуск программы](result.png)

AVL находит ключ `35` и сохраняет баланс после удаления `30`. Trie различает слово и префикс `ca`, выдаёт `car cart cat` и после удаления `car` показывает, что `car` исчезло, а `cart` сохранилось.

![AVL после удаления 30, h означает высоту узла](avl.svg)

![Trie после удаления car, двойной контур отмечает конец слова](trie.svg)

Таблица содержит медиану трёх замеров в микросекундах.

| Порядок | n | BST вставка | BST поиск | AVL вставка | AVL поиск | Trie вставка | Trie поиск |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Случайный | 1000 | 112.15 | 188.60 | 138.12 | 181.33 | 116.59 | 120.33 |
| По возрастанию | 1000 | 1680.58 | 3871.28 | 65.80 | 178.01 | 54.49 | 123.01 |
| Случайный | 5000 | 814.57 | 1369.59 | 980.27 | 1313.18 | 787.73 | 1012.61 |
| По возрастанию | 5000 | 38317.96 | 79801.00 | 398.65 | 1298.27 | 258.16 | 855.92 |
| Случайный | 10000 | 1816.11 | 3236.72 | 2239.94 | 2963.06 | 1659.64 | 2620.94 |
| По возрастанию | 10000 | 156181.24 | 318836.51 | 888.36 | 3043.41 | 574.95 | 2155.98 |

На возрастающем входе обычное BST вырождается в правую цепочку. В проведённом эксперименте его время резко выросло. AVL сохранило короткие пути, а Trie зависело в первую очередь от длины ключа. Эти замеры относятся к шестибуквенным данным. У других строк общие префиксы и число переходов могут отличаться.

Дополнительно проверены все четыре случая поворотов и сохранение баланса после случайных вставок и удалений. Точный поиск и выдача слов с префиксом сверены с эталонным множеством.

## 6. Анализ сложности

| Структура | Вставка и поиск одного ключа | Дополнительные операции |
|---|---|---|
| BST | O(h · L), в худшем случае h = n | Уничтожение Θ(n) по числу узлов |
| AVL | O(L log n) | Удаление O(L log n); один поворот O(1) по числу узлов |
| Trie с `map` | O(L log(σ + 1)) | Удаление той же сложности; поиск префикса зависит от его длины |

n — количество ключей, L — длина ключа, σ — число возможных символов. Сравнение двух строк в BST или AVL может стоить O(L). При фиксированном алфавите переход в Trie имеет постоянную верхнюю границу, поэтому поиск занимает O(L). Вывод слов по префиксу требует времени на поиск его пути, на обход найденного поддерева и на копирование всех строк ответа. Память обычного BST или AVL пропорциональна числу узлов и длинам ключей, у Trie — числу различных непустых префиксов, плюс корень.

## 7. Ответы на контрольные вопросы

**AVL-дерево (пункты 2–11)**

2. AVL — бинарное дерево поиска, у которого в каждом узле разность высот поддеревьев по модулю не превышает единицу.
3. Фактор баланса равен высоте левого поддерева минус высота правого. Пустое поддерево имеет высоту 0.
4. Есть малые левый и правый повороты и двойные левый-правый и правый-левый.
5. Правый поворот нужен при левом перекосе без внутреннего перегиба, левый — при симметричном правом перекосе.
6. При левом перекосе и наклоне левого потомка вправо сначала вращаем потомка влево, затем узел вправо. Для правого перекоса выполняется зеркальная последовательность.
7. Вставка, поиск и удаление требуют O(log n) сравнений при постоянной стоимости сравнения. Высота ограничена O(log n).
8. После вставки или удаления алгоритм сам обновляет высоты и устраняет дисбаланс поворотами.
9. После вставки проверяется весь путь к корню. Для исправления после вставки достаточно одного малого или двойного поворота на первом разбалансированном предке. После удаления исправления могут понадобиться выше по пути.
10. AVL строже ограничивает высоту. Красно-чёрное дерево балансируется по цветам и обычно допускает больший перекос, но даёт логарифмические операции.
11. AVL особенно полезно на отсортированной вставке и в задачах, где важно гарантировать короткий путь поиска.

**Префиксное дерево (пункты 13–17)**

13. Trie — дерево, в котором путь от корня соответствует префиксу. Подходит для словарей, поиска по префиксу и автодополнения.
14. Поиск выполняет один переход на символ. Для переходов через map время O(L log(σ + 1)), а при фиксированном алфавите O(L).
15. Для точного поиска хеш-таблица часто удобнее, хотя вычисление хеша строки требует O(L). Trie поддерживает поиск по префиксу и перечисление слов по порядку.
16. Найти вершину префикса, затем обойти её поддерево. Добавлять в результат строки для вершин с признаком конца слова.
17. При малом числе общих префиксов узлов может быть порядка суммы длин слов. Каждый узел имеет расходы на контейнер и указатели переходов.

## 8. Что объяснить на защите

- **`RotateLeft`, `RotateRight`, `Balance`.** Поднимаю нужного потомка, переношу его внутреннее поддерево и пересчитываю высоты снизу вверх. Если тяжёлый потомок наклонён в другую сторону, сначала поворачиваю его.
- **`InsertAvl` и `EraseAvl`.** Сначала выполняю обычную операцию BST. При возврате из рекурсии обновляю высоту и баланс каждого узла на пути. В случае двух потомков при удалении беру следующий ключ из правого поддерева.
- **`FindPrefix`, `contains`, `WordsWithPrefix`.** Иду по символам. Для точного поиска проверяю флаг конца слова. Для выдачи всех слов запускаю обход из найденной вершины. В узле Trie переходы хранятся в `std::map`.
- **`EraseWord`.** Снимаю признак конца слова. На обратном пути удаляю только ветки, которые больше не нужны ни одному слову.
- **`Measure`.** Все три структуры получают одинаковые шестибуквенные ключи и 2n запросов. Половина запросов успешна. Вставку и поиск измеряю раздельно, подготовку данных и уничтожение исключаю.

## 9. Вывод

Реализовал балансировку AVL и операции над строками в Trie. Сравнил три структуры на одинаковых запросах и увидел, как порядок вставки влияет на обычное BST.

[Git-репозиторий с лабораторными работами](https://github.com/magatem1984-glitch/algorithms-and-data-structures-2-course-)
