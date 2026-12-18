# Лабораторная работа № 3

## Реализация динамического массива. Итераторы

**Вуз** — Северо-Кавказский федеральный университет  
**Направление** — Программная инженерия, 2 курс  
**Учебный год** — 2026/2027  
**Выполнил** — Темирханов Магомед Закриевич  
**Группа** — ПИЖ-б-о-25-1  
**Вариант** — 3, продвинутый уровень  
**Язык программирования** — C++17

## 1. Цель работы

Реализовать шаблонный динамический массив, освоить глубокое копирование и передачу владения памятью, проверить прямые и обратные итераторы с алгоритмами STL.

## 2. Постановка задачи

Реализовать класс `Vector<T>` с конструкторами по умолчанию и заполнения, методами `push_back`, `size`, `print` и оператором `[]`. Выполнить правило пяти и реализовать `sum` и `average` для числовых типов. Добавить прямые итераторы `begin` и `end`, а для продвинутого варианта 3 реализовать `reverse_iterator`, `rbegin` и `rend`.

## 3. Теоретическая часть

Размер показывает число существующих элементов, ёмкость — число мест в выделенной памяти. `std::allocator<T>` выделяет память, а конструкторы элементов вызываются только для занятых мест. Деструктор уничтожает эти элементы и освобождает буфер. При глубоком копировании каждый вектор получает собственный буфер. При перемещении буфер передаётся новому владельцу, а источник становится пустым.

При заполнении буфера ёмкость удваивается. Перенос элементов стоит линейного времени, но переносы происходят только на границах ёмкости. Если копирование при расширении выбрасывает исключение, программа уничтожает уже скопированные элементы и освобождает новый буфер. Старые данные сохраняются.

Обычный итератор — указатель на элемент непрерывного массива. `end()` обозначает позицию за последним элементом. `std::reverse_iterator` оборачивает обычный итератор. При разыменовании он возвращает элемент перед базовой позицией, поэтому `rbegin()` строится из `end()`, а `rend()` — из `begin()`.

## 4. Листинг программы

### `Vector.h`

```cpp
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
```

### `main.cpp`

```cpp
#include "Vector.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

int main() {
  Vector<int> numbers(3, 2);
  numbers[1] = 4;
  numbers.push_back(8);

  std::cout << "Вектор: ";
  numbers.print(std::cout);
  std::cout << "\nРазмер: " << numbers.size()
            << ", ёмкость: " << numbers.capacity()
            << "\nСумма: " << numbers.sum()
            << "\nСреднее: " << numbers.average() << '\n';

  std::cout << "Прямой обход:";
  for (int value : numbers) {
    std::cout << ' ' << value;
  }
  std::cout << '\n';

  const Vector<int>& view = numbers;
  std::cout << "Обратный обход:";
  for (auto it = view.rbegin(); it != view.rend(); ++it) {
    std::cout << ' ' << *it;
  }
  std::cout << '\n';

  Vector<int> copy(numbers);
  *copy.rbegin() = 10;
  std::sort(copy.rbegin(), copy.rend());
  std::cout << "Копия после сортировки по убыванию: ";
  copy.print(std::cout);
  std::cout << "\nОригинал: ";
  numbers.print(std::cout);
  std::cout << '\n';

  Vector<int> assigned;
  assigned = numbers;
  const auto& alias = assigned;
  assigned = alias;
  Vector<int> moved(std::move(copy));
  assigned = std::move(moved);
  std::cout << "После перемещения: ";
  assigned.print(std::cout);
  std::cout << "\nРазмеры источников после перемещения: "
            << copy.size() << ' ' << moved.size() << '\n';

  Vector<std::string> words;
  words.push_back("первый");
  words.push_back("второй");
  std::cout << "Строковый вектор: ";
  words.print(std::cout);
  std::cout << '\n';

  try {
    std::cout << view[view.size()] << '\n';
  } catch (const std::out_of_range& error) {
    std::cout << "Ошибка: " << error.what() << '\n';
  }
  try {
    std::cout << moved.average() << '\n';
  } catch (const std::domain_error& error) {
    std::cout << "Ошибка: " << error.what() << '\n';
  }
}
```

## 5. Результаты работы программы

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic main.cpp -o lab3
./lab3
```

![Сборка и запуск программы](result.png)

Строки прямого и обратного обхода содержат одни и те же элементы в противоположном порядке. Сортировка по обратным итераторам дала убывающий порядок при обычном выводе. Изменение копии оставило исходный вектор прежним. После перемещения источники пусты. Обе проверки ошибочных операций вызвали ожидаемые исключения.

## 6. Анализ сложности

Оценки приведены по числу элементов. Если копирование, сравнение или вывод одного элемента стоит больше O(1), эту стоимость нужно учитывать отдельно.

| Операция | Время | Обоснование |
|---|---|---|
| Конструктор по умолчанию | O(1) | Создаёт пустой объект |
| Конструктор заполнения, конструктор копирования | O(n) | Создают n элементов |
| Деструктор | O(n) | Уничтожает n элементов и освобождает буфер |
| Копирующее присваивание | O(n + m) | Копирует n элементов источника, уничтожает m старых элементов |
| Конструктор перемещения | O(1) | Передаёт указатель, размер и ёмкость |
| Перемещающее присваивание | O(m) | Передаёт буфер за O(1), уничтожает m прежних элементов |
| `size`, `capacity`, `operator[]` | O(1) | Чтение поля или индексный доступ с проверкой |
| `push_back` | O(1) амортизированно, O(n) при расширении | При удвоении ёмкости копируются старые элементы |
| `sum`, `average`, `print` | O(n) | Делают один проход |
| `begin`, `end`, `rbegin`, `rend` | O(1) | Формируют итератор по известной позиции |
| Прямой и обратный обход | O(n) | По одному шагу на элемент |
| Сортировка через обратные итераторы | O(n log n) сравнений | Используется `std::sort` |

При M последовательных добавлениях суммарное число копирований при расширении ограничено геометрической суммой 1 + 2 + 4 + … < 2M. Поэтому суммарная стоимость добавлений O(M), а амортизированная стоимость на одно добавление O(1). Постоянная память вектора пропорциональна его ёмкости. Расширение временно требует O(n) дополнительной памяти. После смены буфера прежние итераторы становятся недействительными.

## 7. Ответы на контрольные вопросы

1. **Почему массив называется динамическим?** Память выделяется во время работы программы, а ёмкость можно изменять при добавлении элементов.
2. **Чем отличается размер от ёмкости?** Размер — число элементов, ёмкость — сколько элементов вмещает текущий буфер без расширения.
3. **Зачем удваивать ёмкость?** При росте на постоянную величину переносы происходят слишком часто и серия из n добавлений может занять Θ(n²). При удвоении объёмы переносов образуют геометрическую прогрессию с суммой O(n).
4. **Какова амортизированная сложность `push_back`?** O(1). Большинство добавлений создают один элемент, а редкие копирования при расширении суммарно занимают O(n) на n операций.
5. **Что такое правило трёх?** Класс, который сам владеет ресурсом, обычно должен определить деструктор, копирующий конструктор и копирующее присваивание.
6. **Что добавляет правило пяти?** Конструктор перемещения и перемещающее присваивание.
7. **Чем различаются копирующий конструктор и присваивание?** Конструктор создаёт новый объект. Присваивание обновляет уже созданный объект и освобождает его прежний ресурс.
8. **Зачем проверять самоприсваивание?** Проверка пропускает ненужное копирование при присваивании самому себе. В прямой реализации она также может предотвратить удаление данных до чтения.
9. **Что такое итератор?** Объект, с помощью которого можно обращаться к элементу и переходить по контейнеру. Указатель на элемент непрерывного массива подходит как итератор произвольного доступа.
10. **Зачем нужны `begin()` и `end()`?** Они задают полуоткрытый диапазон элементов. Итератор `end()` нужен для проверки конца и не разыменовывается.
11. **Как поддержать range-based for?** Предоставить `begin()` и `end()` с итераторами, поддерживающими сравнение, инкремент и разыменование.
12. **Что такое глубокое копирование?** Оно создаёт новый буфер с копиями элементов. При поверхностном копировании указателя два объекта получили бы один адрес.
13. **Зачем нужно перемещение?** Позволяет передать владение буфером без копирования элементов. Источник остаётся корректным объектом.
14. **Зачем перемещающий конструктор помечают `noexcept`?** Он сообщает, что операция не выбрасывает исключений. Стандартные контейнеры могут предпочесть такое перемещение копированию при перераспределении памяти.
15. **Как правильно освобождать память?** Уничтожить все существующие элементы и освободить буфер способом, соответствующим выделению. Для `std::allocator` здесь используются `std::destroy_n` и `deallocate` с исходной ёмкостью.

## 8. Вывод

Реализовал динамический массив с правилом пяти, прямыми и обратными итераторами. Проверил глубокое копирование и передачу буфера при перемещении. Сортировка показала совместимость обратных итераторов со STL.

[Git-репозиторий с лабораторными работами](https://github.com/magatem1984-glitch/algorithms-and-data-structures-2-course-)
