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
