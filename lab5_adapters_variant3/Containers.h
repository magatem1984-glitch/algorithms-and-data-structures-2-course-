#ifndef CONTAINERS_H_
#define CONTAINERS_H_

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

template <typename T>
class Stack {
 public:
  void push(const T& value) {
    data_.push_back(value);
  }

  T pop() {
    T value = top();
    data_.pop_back();
    return value;
  }

  const T& top() const {
    if (isEmpty()) {
      throw std::underflow_error("Стек пуст");
    }
    return data_.back();
  }

  bool isEmpty() const {
    return data_.empty();
  }

 private:
  std::vector<T> data_;
};

namespace detail {

class MaxStack {
 public:
  void push(int value) {
    int maximum = empty() ? value : std::max(value, max());
    data_.push_back({value, maximum});
  }

  int pop() {
    int value = top();
    data_.pop_back();
    return value;
  }

  int top() const {
    return data_.back().value;
  }

  int max() const {
    return data_.back().maximum;
  }

  std::size_t size() const {
    return data_.size();
  }

  bool empty() const {
    return data_.empty();
  }

  int fromBottom(std::size_t index) const {
    return data_[index].value;
  }

 private:
  struct Entry {
    int value;
    int maximum;
  };

  std::vector<Entry> data_;
};

inline int maxOf(const MaxStack& first, const MaxStack& second) {
  if (first.empty()) {
    return second.max();
  }
  if (second.empty()) {
    return first.max();
  }
  return std::max(first.max(), second.max());
}

}  // namespace detail

class Queue {
 public:
  void enqueue(int value) {
    incoming_.push(value);
  }

  int dequeue() {
    prepareFront();
    return outgoing_.pop();
  }

  int front() {
    prepareFront();
    return outgoing_.top();
  }

  bool isEmpty() const {
    return incoming_.empty() && outgoing_.empty();
  }

  int getMax() const {
    checkNotEmpty();
    return detail::maxOf(incoming_, outgoing_);
  }

 private:
  void checkNotEmpty() const {
    if (isEmpty()) {
      throw std::underflow_error("Очередь пуста");
    }
  }

  void prepareFront() {
    checkNotEmpty();
    if (!outgoing_.empty()) {
      return;
    }

    // Переворачиваем порядок во временном стеке и только потом меняем состояние.
    detail::MaxStack reversed;
    for (std::size_t i = incoming_.size(); i > 0; --i) {
      reversed.push(incoming_.fromBottom(i - 1));
    }
    outgoing_ = std::move(reversed);
    incoming_ = detail::MaxStack{};
  }

  detail::MaxStack incoming_;
  detail::MaxStack outgoing_;
};

class Deque {
 public:
  void push_front(int value) {
    left_.push(value);
  }

  void push_back(int value) {
    right_.push(value);
  }

  int pop_front() {
    return take(left_, right_);
  }

  int pop_back() {
    return take(right_, left_);
  }

  bool isEmpty() const {
    return left_.empty() && right_.empty();
  }

  int getMax() const {
    checkNotEmpty();
    return detail::maxOf(left_, right_);
  }

 private:
  void checkNotEmpty() const {
    if (isEmpty()) {
      throw std::underflow_error("Дек пуст");
    }
  }

  int take(detail::MaxStack& target, detail::MaxStack& source) {
    checkNotEmpty();
    if (target.empty()) {
      const std::size_t n = source.size();
      const std::size_t count = n / 2 + n % 2;
      detail::MaxStack transferred;
      detail::MaxStack remaining;

      // Переносим половину со дна противоположного стека, сохраняя порядок дека.
      for (std::size_t i = count; i > 0; --i) {
        transferred.push(source.fromBottom(i - 1));
      }
      for (std::size_t i = count; i < n; ++i) {
        remaining.push(source.fromBottom(i));
      }

      target = std::move(transferred);
      source = std::move(remaining);
    }
    return target.pop();
  }

  detail::MaxStack left_;
  detail::MaxStack right_;
};

class PriorityQueue {
 public:
  void push(int value) {
    heap_.push_back(value);
    heapifyUp(heap_.size() - 1);
  }

  int pop() {
    int value = top();
    heap_.front() = heap_.back();
    heap_.pop_back();
    if (!heap_.empty()) {
      heapifyDown(0);
    }
    return value;
  }

  int top() const {
    if (isEmpty()) {
      throw std::underflow_error("Приоритетная очередь пуста");
    }
    return heap_.front();
  }

  bool isEmpty() const {
    return heap_.empty();
  }

 private:
  void heapifyUp(std::size_t i) {
    while (i > 0) {
      std::size_t parent = (i - 1) / 2;
      if (heap_[parent] >= heap_[i]) {
        break;
      }
      std::swap(heap_[parent], heap_[i]);
      i = parent;
    }
  }

  void heapifyDown(std::size_t i) {
    // Индексы от size / 2 до конца принадлежат листьям.
    while (i < heap_.size() / 2) {
      std::size_t child = 2 * i + 1;
      if (child + 1 < heap_.size() && heap_[child + 1] > heap_[child]) {
        ++child;
      }
      if (heap_[i] >= heap_[child]) {
        break;
      }
      std::swap(heap_[i], heap_[child]);
      i = child;
    }
  }

  std::vector<int> heap_;
};

#endif
