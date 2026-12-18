# Лабораторная работа № 5

## Стек, очередь, дек и приоритетная очередь

**Вуз** — Северо-Кавказский федеральный университет  
**Направление** — Программная инженерия, 2 курс  
**Учебный год** — 2026/2027  
**Выполнил** — Темирханов Магомед Закриевич  
**Группа** — ПИЖ-б-о-25-1  
**Вариант** — 3  
**Язык программирования** — C++17

## 1. Цель работы

Реализовать четыре структуры данных и проверить их на задачах перевода числа, получения максимума и сортировки.

## 2. Постановка задачи

| Структура | Задание варианта 3 |
|---|---|
| Стек | Перевести число из десятичной системы в двоичную |
| Очередь | Найти максимальный элемент в очереди за O(1) |
| Дек | Найти максимальный элемент в деке за O(1) |
| Приоритетная очередь | Выполнить сортировку с помощью приоритетной очереди (Heap Sort) |

## 3. Теоретическая часть

**Стек** работает по принципу LIFO. При делении числа на два остатки получаются от младшего бита к старшему. Стек выдаёт их в нужном порядке. Для отрицательного числа отдельно выводится знак, а для нуля возвращается строка `0`.

**Очередь** работает по принципу FIFO. Новые числа попадают в стек `incoming_`. Когда стек `outgoing_` пуст и требуется первый элемент, программа переносит туда числа в обратном порядке. После этого на вершине находится самое раннее число.

**Дек** позволяет работать с обеих сторон. Вершина `left_` соответствует левому краю, вершина `right_` — правому. Если нужная сторона пуста, примерно половина элементов противоположной стороны переносится в пустой стек с сохранением логического порядка дека.

Очередь и дек используют вспомогательные стеки `MaxStack`. Вместе с каждым значением хранится максимум от дна до этого элемента. После снятия вершины максимум предыдущего состояния снова оказывается на вершине. Максимум всей структуры берётся из одной или двух вершин за O(1), в том числе при одинаковых максимальных значениях.

**Приоритетная очередь** реализована на двоичной максимальной куче. Индекс родителя элемента `i` равен `(i - 1) / 2` при `i > 0`, индексы детей — `2 * i + 1` и `2 * i + 2`. После вставки новый элемент поднимается, а после удаления корня элемент, поставленный на его место, опускается. Для сортировки максимумы извлекаются по одному и записываются с конца массива.

## 4. Листинг программы

### `Containers.h`

```cpp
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
```

### `main.cpp`

```cpp
#include "Containers.h"

#include <iostream>
#include <string>
#include <vector>

std::string toBinary(long long number) {
  if (number == 0) {
    return "0";
  }

  // Беззнаковое вычитание позволяет обработать и минимальный long long.
  auto magnitude = static_cast<unsigned long long>(number);
  if (number < 0) {
    magnitude = 0ULL - magnitude;
  }

  Stack<char> digits;
  while (magnitude > 0) {
    digits.push(magnitude % 2 == 0 ? '0' : '1');
    magnitude /= 2;
  }

  std::string result = number < 0 ? "-" : "";
  while (!digits.isEmpty()) {
    result += digits.pop();
  }
  return result;
}

void heapSort(std::vector<int>& values) {
  PriorityQueue queue;
  for (int value : values) {
    queue.push(value);
  }
  // Максимумы ставим с конца, чтобы получить порядок по возрастанию.
  for (std::size_t i = values.size(); i > 0; --i) {
    values[i - 1] = queue.pop();
  }
}

int main() {
  std::cout << "1. Перевод в двоичную систему\n";
  for (long long number : {0, 42, -13}) {
    std::cout << number << " -> " << toBinary(number) << '\n';
  }
  try {
    Stack<int> empty;
    empty.pop();
  } catch (const std::underflow_error& error) {
    std::cout << "Ошибка: " << error.what() << '\n';
  }

  std::cout << "\n2. Максимум очереди\n";
  Queue queue;
  for (int value : {9, 3, 9, 4}) {
    queue.enqueue(value);
  }
  std::cout << "Первый элемент: " << queue.front()
            << "\nМаксимум: " << queue.getMax() << '\n';
  std::cout << "Удалён: " << queue.dequeue()
            << ", максимум: " << queue.getMax() << '\n';
  queue.dequeue();
  std::cout << "Удалён: " << queue.dequeue()
            << ", максимум: " << queue.getMax() << '\n';
  queue.dequeue();
  try {
    queue.dequeue();
  } catch (const std::underflow_error& error) {
    std::cout << "Ошибка: " << error.what() << '\n';
  }

  std::cout << "\n3. Максимум дека\n";
  Deque deque;
  deque.push_back(4);
  deque.push_front(7);
  deque.push_back(7);
  deque.push_back(-2);
  std::cout << "Максимум: " << deque.getMax() << '\n';
  std::cout << "Слева удалён: " << deque.pop_front()
            << ", максимум: " << deque.getMax() << '\n';
  std::cout << "Справа удалён: " << deque.pop_back() << '\n';
  std::cout << "Справа удалён: " << deque.pop_back()
            << ", максимум: " << deque.getMax() << '\n';
  std::cout << "Остался: " << deque.pop_front() << '\n';
  try {
    deque.pop_back();
  } catch (const std::underflow_error& error) {
    std::cout << "Ошибка: " << error.what() << '\n';
  }

  std::cout << "\n4. Сортировка через приоритетную очередь\n";
  std::vector<int> values{8, -3, 5, 5, 0, 2};
  heapSort(values);
  std::cout << "Отсортированный массив:";
  for (int value : values) {
    std::cout << ' ' << value;
  }
  std::cout << '\n';
}
```

## 5. Результаты работы программы

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic main.cpp -o lab5
./lab5
```

![Сборка и запуск программы](result.png)

В первом примере переводятся 0, 42 и −13. В очереди и деке встречаются повторяющиеся максимумы. После удаления одного экземпляра максимум сохраняется, пока в структуре есть другой такой же элемент. Сортировка обрабатывает отрицательное число и два одинаковых значения. Попытки удаления из пустого стека, очереди и дека вызывают исключения.

## 6. Анализ сложности

Пусть n — число элементов в структуре. Для шаблонного стека считаем копирование одного элемента операцией постоянной стоимости.

| Структура | Операция | Время |
|---|---|---|
| Стек | `push` | O(1) амортизированно, O(n) при расширении массива |
| Стек | `pop`, `top`, `isEmpty` | O(1) |
| Очередь | `enqueue` | O(1) амортизированно, O(n) при расширении массива |
| Очередь | `dequeue`, `front` | O(1) амортизированно, O(n) при переносе |
| Очередь | `getMax`, `isEmpty` | O(1) в худшем случае |
| Дек | `push_front`, `push_back` | O(1) амортизированно, O(n) при расширении массива |
| Дек | `pop_front`, `pop_back` | O(1) амортизированно, O(n) при перераспределении |
| Дек | `getMax`, `isEmpty` | O(1) в худшем случае |
| Приоритетная очередь | `push` | O(log n) амортизированно, O(n) при расширении массива |
| Приоритетная очередь | `pop`, `heapifyUp`, `heapifyDown` | O(log n) |
| Приоритетная очередь | `top`, `isEmpty` | O(1) |

В очереди элемент переносится из входного стека в выходной не более одного раза. В деке после перераспределения размеры половин отличаются не более чем на один, поэтому разность размеров уменьшается на Θ(n). Между перераспределениями каждая операция изменения меняет эту разность не более чем на один. Это даёт O(1) амортизированного времени на удаление с учётом переносов.

Перевод использует O(k) времени и памяти, где k — число двоичных цифр. Сортировка выполняет n вставок и n извлечений из кучи. Время в худшем случае O(n log n), дополнительная память для кучи O(n). Сами структуры хранят O(n) записей, а выделенная ёмкость массивов может сохраняться после удалений.

## 7. Ответы на контрольные вопросы

1. **Что означает LIFO?** Последний добавленный элемент извлекается первым. Вставка и удаление происходят на вершине.
2. **Что означает FIFO?** Первым удаляется элемент, который был добавлен раньше остальных. Вставка идёт в конец, удаление — из начала.
3. **Чем дек отличается от очереди?** Дек позволяет вставлять и удалять с двух концов. Обычная очередь добавляет в конец и удаляет из начала.
4. **Что такое приоритетная очередь?** Структура, извлекающая элемент с наивысшим приоритетом. Она применяется, например, при планировании задач и в алгоритме Дейкстры.
5. **Как сделать стек на динамическом массиве?** Хранить элементы подряд. Добавление и удаление происходят с конца массива, а при нехватке места буфер расширяется.
6. **Как сделать очередь на кольцевом буфере?** Хранить индекс головы и количество элементов. Позиция вставки вычисляется как `(head + size) % capacity`, при удалении голова сдвигается по модулю ёмкости.
7. **Почему приоритетную очередь реализуют на куче?** Лучший по приоритету элемент находится в корне. Восстановление свойства кучи после вставки или удаления проходит по одному пути длины O(log n).
8. **Какова сложность операций стека?** `pop` занимает O(1). `push` занимает O(1) амортизированно, а отдельное добавление при расширении массива может занять O(n).
9. **Какова сложность операций очереди?** В кольцевом буфере с фиксированной ёмкостью обе операции занимают O(1), если добавление допустимо. У очереди на двух стеках вставка и удаление занимают O(1) амортизированно.
10. **Какова сложность операций приоритетной очереди?** Чтение корня занимает O(1). Вставка и извлечение требуют просеивания высотой O(log n). При вставке динамический массив может дополнительно расшириться.
11. **Как проверить правильность скобок?** Открывающие скобки помещать в стек. При закрывающей проверить тип вершины и снять её. Ошибка возникает при несовпадении типов, закрывающей скобке с пустым стеком или остатке элементов после обработки.
12. **Как сделать очередь на двух стеках?** Добавлять во входной стек, удалять из выходного. Когда выходной пуст, переложить туда входной в обратном порядке. Каждый элемент переносится один раз, поэтому стоимость операции амортизированно O(1).
13. **Как сделать дек на двусвязном списке?** Хранить голову и хвост. При вставке или удалении с любой стороны обновлять соответствующий конец и связи соседей. Каждая операция требует O(1).
14. **Как сделать дек на кольцевом буфере?** При вставке слева сдвигать голову назад по модулю ёмкости, при удалении слева — вперёд. Правый край вычислять по голове и размеру.
15. **Как получать минимум стека за O(1)?** Вместе с каждым элементом хранить минимум всех элементов от дна до него. Тогда текущий минимум лежит в записи вершины.

## 8. Вывод

Реализовал стек, очередь, дек и приоритетную очередь на максимальной куче. Использовал сохраняемые максимумы для запросов за O(1), реализовал перевод числа в двоичную систему и сортировку через извлечение максимума из кучи.

[Git-репозиторий с лабораторными работами](https://github.com/magatem1984-glitch/algorithms-and-data-structures-2-course-)
