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
