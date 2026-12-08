#ifndef LINKED_LIST_H_
#define LINKED_LIST_H_

#include <cstddef>
#include <iterator>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace detail {

template <typename T>
struct SingleNode {
  T value;
  SingleNode* next = nullptr;
};

template <typename T>
struct DoubleNode {
  T value;
  DoubleNode* next = nullptr;
  DoubleNode* prev = nullptr;
};

}  // namespace detail

template <typename T, bool Doubly>
class LinkedList {
 private:
  using Node = std::conditional_t<Doubly, detail::DoubleNode<T>,
                                  detail::SingleNode<T>>;

  Node* head_ = nullptr;
  Node* tail_ = nullptr;
  std::size_t size_ = 0;

  void linkAfter(Node* prev, Node* node) {
    Node* next = prev ? prev->next : head_;
    node->next = next;
    if (prev) {
      prev->next = node;
    } else {
      head_ = node;
    }

    if constexpr (Doubly) {
      node->prev = prev;
      if (next) {
        next->prev = node;
      }
    }
    if (!next) {
      tail_ = node;
    }
    ++size_;
  }

  void unlink(Node* prev, Node* node) {
    Node* next = node->next;
    if (prev) {
      prev->next = next;
    } else {
      head_ = next;
    }

    if constexpr (Doubly) {
      if (next) {
        next->prev = prev;
      }
    }
    if (!next) {
      tail_ = prev;
    }
    delete node;
    --size_;
  }

  Node* nodeAt(std::size_t index) const {
    if (index >= size_) {
      throw std::out_of_range("Индекс вне списка");
    }
    if constexpr (Doubly) {
      // Идём от ближайшего конца списка.
      if (size_ - 1 - index < index) {
        Node* node = tail_;
        for (std::size_t i = size_ - 1; i > index; --i) {
          node = node->prev;
        }
        return node;
      }
    }

    Node* node = head_;
    while (index > 0) {
      node = node->next;
      --index;
    }
    return node;
  }

 public:
  class const_iterator {
   public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;
    using pointer = const T*;
    using reference = const T&;

    const_iterator() = default;

    reference operator*() const {
      return node_->value;
    }

    pointer operator->() const {
      return std::addressof(node_->value);
    }

    const_iterator& operator++() {
      node_ = node_->next;
      return *this;
    }

    const_iterator operator++(int) {
      const_iterator old = *this;
      ++(*this);
      return old;
    }

    bool operator==(const_iterator other) const {
      return owner_ == other.owner_ && node_ == other.node_;
    }

    bool operator!=(const_iterator other) const {
      return !(*this == other);
    }

   private:
    friend class LinkedList;

    const_iterator(const LinkedList* owner, Node* node)
        : owner_(owner), node_(node) {}

    const LinkedList* owner_ = nullptr;
    Node* node_ = nullptr;
  };

  LinkedList() = default;
  LinkedList(const LinkedList&) = delete;
  LinkedList& operator=(const LinkedList&) = delete;

  ~LinkedList() {
    clear();
  }

  void push_front(const T& value) {
    linkAfter(nullptr, new Node{value});
  }

  void push_back(const T& value) {
    linkAfter(tail_, new Node{value});
  }

  void pop_front() {
    if (empty()) {
      throw std::out_of_range("Список пуст");
    }
    unlink(nullptr, head_);
  }

  void pop_back() {
    if (empty()) {
      throw std::out_of_range("Список пуст");
    }

    if constexpr (Doubly) {
      unlink(tail_->prev, tail_);
    } else {
      Node* prev = nullptr;
      if (head_ != tail_) {
        prev = head_;
        while (prev->next != tail_) {
          prev = prev->next;
        }
      }
      unlink(prev, tail_);
    }
  }

  const_iterator find(const T& value) const {
    for (Node* node = head_; node; node = node->next) {
      if (node->value == value) {
        return const_iterator(this, node);
      }
    }
    return end();
  }

  bool remove(const T& value) {
    Node* prev = nullptr;
    for (Node* node = head_; node; node = node->next) {
      if (node->value == value) {
        unlink(prev, node);
        return true;
      }
      prev = node;
    }
    return false;
  }

  void insert_after(const_iterator pos, const T& value) {
    if (pos.owner_ != this || !pos.node_) {
      throw std::invalid_argument("Неверная позиция вставки");
    }
    linkAfter(pos.node_, new Node{value});
  }

  void erase(const_iterator pos) {
    if (pos.owner_ != this || !pos.node_) {
      throw std::invalid_argument("Неверная позиция удаления");
    }
    if constexpr (Doubly) {
      unlink(pos.node_->prev, pos.node_);
    } else {
      Node* prev = nullptr;
      for (Node* node = head_; node != pos.node_; node = node->next) {
        prev = node;
      }
      unlink(prev, pos.node_);
    }
  }

  void removeDuplicates() {
    // Сохраняем первое вхождение каждого значения.
    for (Node* first = head_; first; first = first->next) {
      Node* prev = first;
      while (prev->next) {
        Node* candidate = prev->next;
        if (candidate->value == first->value) {
          unlink(prev, candidate);
        } else {
          prev = candidate;
        }
      }
    }
  }

  const T& max() const {
    if (empty()) {
      throw std::out_of_range("Список пуст");
    }
    Node* best = head_;
    for (Node* node = head_->next; node; node = node->next) {
      if (best->value < node->value) {
        best = node;
      }
    }
    return best->value;
  }

  T& operator[](std::size_t index) {
    return nodeAt(index)->value;
  }

  const T& operator[](std::size_t index) const {
    return nodeAt(index)->value;
  }

  bool empty() const {
    return head_ == nullptr;
  }

  std::size_t size() const {
    return size_;
  }

  const_iterator begin() const {
    return const_iterator(this, head_);
  }

  const_iterator end() const {
    return const_iterator(this, nullptr);
  }

  void print(std::ostream& out) const {
    out << '[';
    for (Node* node = head_; node; node = node->next) {
      out << node->value;
      if (node->next) {
        out << ' ';
      }
    }
    out << ']';
  }

  void printReverse(std::ostream& out) const {
    static_assert(Doubly, "Обратный вывод требует двусвязного списка");
    out << '[';
    for (Node* node = tail_; node; node = node->prev) {
      out << node->value;
      if (node->prev) {
        out << ' ';
      }
    }
    out << ']';
  }

  void clear() {
    while (head_) {
      unlink(nullptr, head_);
    }
  }
};

template <typename T>
using SinglyLinkedList = LinkedList<T, false>;

template <typename T>
using DoublyLinkedList = LinkedList<T, true>;

#endif
