#ifndef VECTOR_H_
#define VECTOR_H_

#include <cstddef>
#include <iterator>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <type_traits>
#include <utility>

template <typename T>
class Vector {
 public:
  using iterator = T*;
  using const_iterator = const T*;
  using reverse_iterator = std::reverse_iterator<iterator>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;

  Vector() = default;

  Vector(std::size_t n, const T& value) {
    if (n == 0) {
      return;
    }
    data_ = allocate(n);
    try {
      std::uninitialized_fill_n(data_, n, value);
    } catch (...) {
      allocator_.deallocate(data_, n);
      throw;
    }
    size_ = capacity_ = n;
  }

  Vector(const Vector& other) {
    if (other.size_ == 0) {
      return;
    }
    data_ = allocate(other.size_);
    try {
      std::uninitialized_copy_n(other.data_, other.size_, data_);
    } catch (...) {
      allocator_.deallocate(data_, other.size_);
      throw;
    }
    size_ = capacity_ = other.size_;
  }

  Vector(Vector&& other) noexcept {
    swap(other);
  }

  ~Vector() {
    release();
  }

  Vector& operator=(const Vector& other) {
    if (this != &other) {
      Vector copy(other);
      swap(copy);
    }
    return *this;
  }

  Vector& operator=(Vector&& other) noexcept {
    if (this != &other) {
      Vector moved(std::move(other));
      swap(moved);
    }
    return *this;
  }

  std::size_t size() const {
    return size_;
  }

  std::size_t capacity() const {
    return capacity_;
  }

  T& operator[](std::size_t index) {
    return const_cast<T&>(std::as_const(*this)[index]);
  }

  const T& operator[](std::size_t index) const {
    if (index >= size_) {
      throw std::out_of_range("Индекс вне вектора");
    }
    return data_[index];
  }

  void push_back(const T& value) {
    if (size_ < capacity_) {
      std::allocator_traits<Allocator>::construct(
          allocator_, data_ + size_, value);
      ++size_;
      return;
    }

    const std::size_t limit =
        std::allocator_traits<Allocator>::max_size(allocator_);
    if (size_ == limit) {
      throw std::length_error("Достигнут максимальный размер вектора");
    }
    const std::size_t next = capacity_ == 0 ? 1 :
        (capacity_ <= limit / 2 ? capacity_ * 2 : limit);
    T* buffer = allocate(next);
    std::size_t copied = 0;
    try {
      for (; copied < size_; ++copied) {
        std::allocator_traits<Allocator>::construct(
            allocator_, buffer + copied, data_[copied]);
      }
      // Старый буфер ещё жив, поэтому допустимо вызвать push_back(v[0]).
      std::allocator_traits<Allocator>::construct(
          allocator_, buffer + copied, value);
    } catch (...) {
      std::destroy_n(buffer, copied);
      allocator_.deallocate(buffer, next);
      throw;
    }

    release();
    data_ = buffer;
    size_ = copied + 1;
    capacity_ = next;
  }

  long double sum() const {
    static_assert(std::is_arithmetic_v<T>, "sum требует числового типа");
    long double result = 0;
    for (const T& value : *this) {
      result += value;
    }
    return result;
  }

  long double average() const {
    if (size_ == 0) {
      throw std::domain_error("Среднее пустого вектора не определено");
    }
    return sum() / size_;
  }

  void print(std::ostream& out) const {
    out << '[';
    for (std::size_t i = 0; i < size_; ++i) {
      if (i != 0) {
        out << ' ';
      }
      out << data_[i];
    }
    out << ']';
  }

  iterator begin() noexcept {
    return data_;
  }

  const_iterator begin() const noexcept {
    return data_;
  }

  iterator end() noexcept {
    return size_ == 0 ? data_ : data_ + size_;
  }

  const_iterator end() const noexcept {
    return size_ == 0 ? data_ : data_ + size_;
  }

  reverse_iterator rbegin() noexcept {
    return reverse_iterator(end());
  }

  const_reverse_iterator rbegin() const noexcept {
    return const_reverse_iterator(end());
  }

  reverse_iterator rend() noexcept {
    return reverse_iterator(begin());
  }

  const_reverse_iterator rend() const noexcept {
    return const_reverse_iterator(begin());
  }

 private:
  using Allocator = std::allocator<T>;

  T* allocate(std::size_t n) {
    return allocator_.allocate(n);
  }

  void release() noexcept {
    if (data_ != nullptr) {
      std::destroy_n(data_, size_);
      allocator_.deallocate(data_, capacity_);
    }
  }

  void swap(Vector& other) noexcept {
    std::swap(data_, other.data_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
  }

  Allocator allocator_;
  T* data_ = nullptr;
  std::size_t size_ = 0;
  std::size_t capacity_ = 0;
};

#endif
