# Лабораторная работа № 9

## Бинарное дерево. Обходы. BST

**Вуз** — Северо-Кавказский федеральный университет  
**Направление** — Программная инженерия, 2 курс  
**Учебный год** — 2026/2027  
**Выполнил** — Темирханов Магомед Закриевич  
**Группа** — ПИЖ-б-о-25-1  
**Вариант** — 3  
**Язык программирования** — C++17

## 1. Цель работы

Реализовать обходы бинарного дерева, операции BST и поиск k-го наибольшего элемента.

## 2. Постановка задачи

1. Реализовать прямой, симметричный и обратный обходы обычного бинарного дерева. Для варианта 3 вычислить высоту. Добавить уровневый обход для демонстрации.
2. Реализовать вставку, поиск, симметричный обход BST и поиск k-го наибольшего элемента.
3. Построить BST из 20 различных случайных ключей, вывести отсортированный обход, минимум, максимум и высоту. Удалить введённый ключ и вывести дерево после удаления.

## 3. Теоретическая часть и идея решения

В обычном бинарном дереве каждый узел имеет не более двух потомков. BST дополнительно хранит меньшие ключи слева, большие справа. Поэтому одно сравнение позволяет выбрать направление поиска. В задаче одинаковые ключи игнорируются. Высота считается в узлах: 0 у пустого дерева и 1 у листа.

## 4. Листинг программы

### `main.cpp`

```cpp
#include <algorithm>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <queue>
#include <random>
#include <vector>

struct Node {
  explicit Node(int value) : key(value) {}

  int key;
  std::unique_ptr<Node> left;
  std::unique_ptr<Node> right;
};

void preOrder(const Node* node, std::vector<int>& result) {
  if (!node) {
    return;
  }
  result.push_back(node->key);
  preOrder(node->left.get(), result);
  preOrder(node->right.get(), result);
}

void inOrder(const Node* node, std::vector<int>& result) {
  if (!node) {
    return;
  }
  inOrder(node->left.get(), result);
  result.push_back(node->key);
  inOrder(node->right.get(), result);
}

void postOrder(const Node* node, std::vector<int>& result) {
  if (!node) {
    return;
  }
  postOrder(node->left.get(), result);
  postOrder(node->right.get(), result);
  result.push_back(node->key);
}

std::vector<int> levelOrder(const Node* root) {
  std::vector<int> result;
  if (!root) {
    return result;
  }
  std::queue<const Node*> queue;
  queue.push(root);
  while (!queue.empty()) {
    const Node* node = queue.front();
    queue.pop();
    result.push_back(node->key);
    if (node->left) {
      queue.push(node->left.get());
    }
    if (node->right) {
      queue.push(node->right.get());
    }
  }
  return result;
}

int Height(const Node* node) {
  return node ? 1 + std::max(Height(node->left.get()),
                              Height(node->right.get())) : 0;
}

class Bst {
 private:
  std::unique_ptr<Node> root_;

  static const Node* Extreme(const Node* node, bool minimum) {
    while (node) {
      const auto& child = minimum ? node->left : node->right;
      if (!child) {
        break;
      }
      node = child.get();
    }
    return node;
  }

  static std::optional<int> KthLargest(const Node* node, std::size_t& k) {
    if (!node) {
      return std::nullopt;
    }
    if (auto result = KthLargest(node->right.get(), k)) {
      return result;
    }
    if (--k == 0) {
      return node->key;
    }
    return KthLargest(node->left.get(), k);
  }

  static void WriteNodes(std::ostream& out, const Node* node) {
    if (!node) {
      return;
    }
    out << "  \"" << node->key << "\";\n";
    for (bool left : {true, false}) {
      const auto& child = left ? node->left : node->right;
      if (child) {
        out << "  \"" << node->key << "\" -> \"" << child->key
            << "\" [label=\"" << (left ? "Л" : "П") << "\"];\n";
        WriteNodes(out, child.get());
      }
    }
  }

 public:
  bool insert(int key) {
    auto* link = &root_;
    while (*link) {
      if (key == (*link)->key) {
        return false;
      }
      link = key < (*link)->key ? &(*link)->left : &(*link)->right;
    }
    *link = std::make_unique<Node>(key);
    return true;
  }

  bool search(int key) const {
    const Node* node = root_.get();
    while (node) {
      if (key == node->key) {
        return true;
      }
      node = key < node->key ? node->left.get() : node->right.get();
    }
    return false;
  }

  std::vector<int> Sorted() const {
    std::vector<int> result;
    inOrder(root_.get(), result);
    return result;
  }

  std::optional<int> Minimum() const {
    const Node* node = Extreme(root_.get(), true);
    return node ? std::optional<int>(node->key) : std::nullopt;
  }

  std::optional<int> Maximum() const {
    const Node* node = Extreme(root_.get(), false);
    return node ? std::optional<int>(node->key) : std::nullopt;
  }

  int GetHeight() const {
    return Height(root_.get());
  }

  bool remove(int key) {
    auto* link = &root_;
    while (*link && (*link)->key != key) {
      link = key < (*link)->key ? &(*link)->left : &(*link)->right;
    }
    if (!*link) {
      return false;
    }

    if ((*link)->left && (*link)->right) {
      auto* successor = &(*link)->right;
      while ((*successor)->left) {
        successor = &(*successor)->left;
      }
      // Преемник может иметь правого потомка, но левого у него нет.
      (*link)->key = (*successor)->key;
      link = successor;
    }
    auto removed = std::move(*link);
    *link =
        removed->left ? std::move(removed->left) : std::move(removed->right);
    return true;
  }

  std::optional<int> KthLargest(std::size_t k) const {
    return k == 0 ? std::nullopt : KthLargest(root_.get(), k);
  }

  std::vector<int> Levels() const {
    return levelOrder(root_.get());
  }

  bool SaveDot(const char* filename) const {
    std::ofstream out(filename);
    out << "digraph BST {\n  node [shape=circle];\n";
    WriteNodes(out, root_.get());
    out << "}\n";
    out.close();
    return static_cast<bool>(out);
  }
};

void Print(const char* label, const std::vector<int>& values) {
  std::cout << label;
  for (int value : values) {
    std::cout << ' ' << value;
  }
  std::cout << '\n';
}

int main() {
  // У обычного дерева левый потомок может быть больше корня.
  Node tree(5);
  tree.left = std::make_unique<Node>(9);
  tree.right = std::make_unique<Node>(2);
  tree.left->right = std::make_unique<Node>(4);
  std::vector<int> path;
  preOrder(&tree, path);
  Print("Прямой обход:", path);
  path.clear();
  inOrder(&tree, path);
  Print("Симметричный обход:", path);
  path.clear();
  postOrder(&tree, path);
  Print("Обратный обход:", path);
  Print("Обход по уровням:", levelOrder(&tree));
  std::cout << "Высота обычного дерева: " << Height(&tree) << "\n\n";

  std::mt19937 generator(42);
  std::uniform_int_distribution<int> distribution(1, 99);
  Bst bst;
  std::vector<int> keys;
  while (keys.size() < 20) {
    const int key = distribution(generator);
    if (bst.insert(key)) {
      keys.push_back(key);
    }
  }
  Print("Порядок вставки в BST:", keys);
  Print("Симметричный обход BST:", bst.Sorted());
  std::cout << "Минимум: " << *bst.Minimum()
            << "\nМаксимум: " << *bst.Maximum()
            << "\nВысота BST: " << bst.GetHeight()
            << "\nТретий наибольший: " << *bst.KthLargest(3)
            << "\nПоиск " << keys.front() << ": "
            << (bst.search(keys.front()) ? "найден" : "не найден") << '\n';
  if (!bst.SaveDot("before.dot")) {
    std::cerr << "Не удалось записать before.dot\n";
    return 1;
  }

  int key;
  std::cout << "Введите ключ для удаления: ";
  if (!(std::cin >> key)) {
    std::cerr << "Ожидалось целое число\n";
    return 1;
  }
  std::cout << (bst.remove(key) ? "Ключ удалён\n" : "Ключ не найден\n");
  Print("BST после удаления:", bst.Sorted());
  Print("Обход BST по уровням:", bst.Levels());
  if (!bst.SaveDot("after.dot")) {
    std::cerr << "Не удалось записать after.dot\n";
    return 1;
  }
  return 0;
}
```

## 5. Результаты работы

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp -o lab9
./lab9
```

![Сборка и запуск программы](result.png)

У обычного дерева прямой обход `5 9 4 2`, симметричный `9 4 5 2`, обратный `4 9 2 5`, уровневый `5 9 2 4`. Высота равна 3.

В демонстрационном запуске BST содержит 20 ключей. Минимум — 3, максимум — 97, высота — 6, третий наибольший — 86. На вход подан ключ `38`. Он был корнем с двумя потомками. После удаления его заменил 45, а симметричный обход остался отсортированным.

![BST до удаления ключа 38](before.svg)

![BST после удаления ключа 38](after.svg)

Команды для обновления схем после своего запуска:

```bash
dot -Tsvg before.dot -o before.svg
dot -Tsvg after.dot -o after.svg
```

Дополнительно проверены удаление листа, одного узла с единственным потомком и узла с двумя потомками, поиск отсутствующего ключа, пустое дерево и некорректный k. Случайные вставки и удаления сверены со `std::set`.

## 6. Анализ сложности

| Операция | Время | Дополнительная память без выходных данных |
|---|---|---|
| Вставка и поиск | O(h) | O(1) |
| Удаление | O(h) | O(1) |
| Минимум и максимум | O(h) | O(1) |
| Три рекурсивных обхода, высота | Θ(n) | O(h) |
| Обход по уровням | Θ(n) | O(w), очередь |
| k-й наибольший при корректном k | O(h + k) | O(h) |
| Запись схемы и уничтожение | Θ(n) | O(h), стек |

Здесь n — число узлов, h — высота, w — максимальная ширина. Если k больше числа узлов, обратный симметричный обход посетит всё дерево и вернёт отсутствие результата. BST при последовательной вставке отсортированных ключей может иметь высоту n.

## 7. Ответы на контрольные вопросы

1. Бинарное дерево состоит из узлов, у каждого не более двух потомков. Есть корень, внутренние узлы и листья.
2. В BST все ключи слева от узла меньше его ключа, а справа — больше. Для обычного дерева этого требования нет.
3. Прямой обход посещает корень первым, симметричный — между поддеревьями, обратный — после них. Уровневый идёт по слоям через очередь.
4. Симметричный обход BST выдаёт ключи по возрастанию. Сначала обходится левое поддерево, затем узел и правое.
5. Поиск, вставка и удаление занимают O(h), где h — высота. Для сбалансированного дерева это O(log n), для цепочки O(n).
6. При вставке отсортированных различных ключей без балансировки дерево вырождается в цепочку.
7. У листа просто удаляем узел. При одном потомке заменяем узел потомком. При двух используем преемника или предшественника.
8. Для минимума идти от корня по левым ссылкам до конца. Для максимума — по правым.
9. У пустого дерева высота 0. У непустого — 1 плюс максимум высот двух поддеревьев.
10. Наименьший общий предок — самый глубокий узел, который является предком обоих узлов или совпадает с одним из них.
11. Рекурсивно передавать допустимые нижнюю и верхнюю границы ключа. Для левой ветки верхняя граница — текущий ключ, для правой он становится нижней.
12. У сбалансированного дерева высота ограничена логарифмом числа узлов. Тогда путь при поиске или вставке остаётся коротким.
13. Получить ключи симметричным обходом, затем рекурсивно выбирать средний ключ как корень каждого диапазона.
14. Первый ключ pre-order — корень. Найти его в in-order и разделить левое и правое поддеревья, затем рекурсивно повторить. Для однозначности предполагаются различные ключи.
15. Использовать явный стек. Для in-order сначала опускаться влево, затем извлекать из стека узел, посещать его и переходить вправо.

## 8. Что объяснить на защите

- **`preOrder`, `inOrder`, `postOrder`.** Три функции различаются местом, где я записываю ключ — до, между или после вызовов для потомков. `levelOrder` использует очередь и проходит уровни сверху вниз.
- **`insert`, `search`, `Height`.** По сравнению ключей выбираю одну ветку. Вставка создаёт узел на первой свободной позиции. Для высоты беру максимум двух высот и добавляю единицу.
- **`KthLargest`.** Обхожу сначала правое поддерево, затем узел, затем левое. Счётчик k уменьшаю при посещении ключа. Когда k становится нулём, останавливаюсь.
- **`remove`.** Нахожу ссылку на удаляемый узел. Если потомков два, нахожу минимум правого поддерева и записываю его ключ на место удаляемого. Затем переключаюсь на ссылку на преемника. У него нет левого потомка, поэтому можно сразу убрать узел и поставить на его место оставшегося потомка. Удаление проходит без рекурсии. `unique_ptr` освобождает память узла.
- **`SaveDot`.** Записываю вершины и рёбра в Graphviz. Уникальные ключи в кавычках служат идентификаторами узлов. Метки «Л» и «П» показывают сторону потомка.

## 9. Вывод

Проверил четыре обхода, высоту дерева, поиск и удаление BST. Обратный симметричный обход позволил найти k-й наибольший ключ без предварительной сортировки.

[Git-репозиторий с лабораторными работами](https://github.com/magatem1984-glitch/algorithms-and-data-structures-2-course-)
