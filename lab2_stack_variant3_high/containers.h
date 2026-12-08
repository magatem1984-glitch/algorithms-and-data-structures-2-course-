#ifndef CONTAINERS_H_
#define CONTAINERS_H_

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace lab {

template <typename T>
T abs(T value) {
  static_assert(std::is_arithmetic_v<T> && !std::is_same_v<T, bool>);
  if constexpr (std::is_integral_v<T> && std::is_signed_v<T>) {
    if (value == std::numeric_limits<T>::min()) {
      throw std::overflow_error("Модуль не представим в исходном типе");
    }
  }
  if constexpr (std::is_unsigned_v<T>) {
    return value;
  }
  return value == T{} ? T{} : (value < T{} ? -value : value);
}

}  // namespace lab

template <typename T>
class ArrayWrapper {
 public:
  explicit ArrayWrapper(std::size_t n) : data_(n) {}

  const T& get(std::size_t index) const {
    return data_.at(index);
  }

  void set(std::size_t index, const T& value) {
    data_.at(index) = value;
  }

  std::size_t getSize() const {
    return data_.size();
  }

 private:
  std::vector<T> data_;
};

template <typename T>
bool linearSearch(const ArrayWrapper<T>& array, const T& value) {
  for (std::size_t i = 0; i < array.getSize(); ++i) {
    if (array.get(i) == value) {
      return true;
    }
  }
  return false;
}

template <typename T>
bool binarySearch(const ArrayWrapper<T>& array, const T& value) {
  std::size_t left = 0;
  std::size_t right = array.getSize();

  // Искомый элемент может находиться в полуинтервале [left, right).
  while (left < right) {
    std::size_t mid = left + (right - left) / 2;
    if (array.get(mid) < value) {
      left = mid + 1;
    } else {
      right = mid;
    }
  }
  return left < array.getSize() && array.get(left) == value;
}

template <typename T>
class Stack {
 private:
  struct Node {
    T value;
    Node* next;
  };

  Node* head_ = nullptr;
  std::size_t size_ = 0;

  void removeTop() {
    Node* old = head_;
    head_ = old->next;
    delete old;
    --size_;
  }

 public:
  Stack() = default;
  Stack(const Stack&) = delete;
  Stack& operator=(const Stack&) = delete;

  ~Stack() {
    while (head_ != nullptr) {
      removeTop();
    }
  }

  void push(const T& value) {
    head_ = new Node{value, head_};
    ++size_;
  }

  T pop() {
    // Копируем значение до удаления узла.
    T value = top();
    removeTop();
    return value;
  }

  const T& top() const {
    if (isEmpty()) {
      throw std::out_of_range("Стек пуст");
    }
    return head_->value;
  }

  bool isEmpty() const {
    return head_ == nullptr;
  }

  std::size_t size() const {
    return size_;
  }
};

#endif
