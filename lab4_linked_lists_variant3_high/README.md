# Лабораторная работа № 4

## Односвязный и двусвязный списки

**Вуз** — Северо-Кавказский федеральный университет  
**Направление** — Программная инженерия, 2 курс  
**Учебный год** — 2026/2027  
**Выполнил** — Темирханов Магомед Закриевич  
**Группа** — ПИЖ-б-о-25-1  
**Вариант** — 3, продвинутый уровень  
**Язык программирования** — C++17

## 1. Цель работы

Реализовать односвязный и двусвязный списки, научиться обновлять связи при вставке и удалении и сравнить время работы списков при доступе по индексу и удалении с конца.

## 2. Постановка задачи

Реализовать оба шаблонных списка, `SinglyLinkedList<T>` и `DoublyLinkedList<T>`, с базовыми операциями и итераторами. Для варианта 3 продвинутого уровня добавить `operator[]` и оценить сложность индексного доступа. По требованиям предыдущих уровней реализовать поиск максимума и удаление дубликатов с сохранением первого вхождения. Сравнить производительность списков экспериментально.

## 3. Теоретическая часть

Список состоит из отдельно выделенных узлов. Узел хранит значение и указатель на следующий узел. В двусвязном списке есть указатель на предыдущий узел. `head_` указывает на первый узел, `tail_` — на последний. У пустого списка оба указателя равны `nullptr`. У списка из одного элемента они указывают на один узел.

Обе реализации используют один шаблон `LinkedList<T, Doubly>`. По параметру `Doubly` компилятор выбирает структуру узла. У односвязного узла поля `prev` нет. У двусвязного списка при вставке и удалении обновляются связи в обе стороны.

Итератор для чтения хранит указатель на узел и ссылку на список в виде указателя. Переход вперёд следует по `next`. Итератор `end()` обозначает позицию после последнего элемента. Удаление узла делает недействительными итераторы на этот узел. Деструктор освобождает все оставшиеся узлы, а копирование списка запрещено, чтобы два объекта не владели одними узлами.

## 4. Листинг программы

### `LinkedList.h`

```cpp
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
```

### `main.cpp`

```cpp
#include "LinkedList.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>

template <typename List>
double measureIndex(int n) {
  List list;
  for (int i = 0; i < n; ++i) {
    list.push_back(i);
  }

  std::array<double, 5> times{};
  for (double& time : times) {
    std::int64_t sum = 0;
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < n; ++i) {
      sum += list[i];
    }
    const auto stop = std::chrono::steady_clock::now();
    time = std::chrono::duration<double, std::micro>(stop - start).count();

    if (sum != 1LL * n * (n - 1) / 2) {
      throw std::logic_error("Неверная сумма элементов");
    }
  }
  std::sort(times.begin(), times.end());
  return times[times.size() / 2];
}

template <typename List>
double measurePopBack(int n) {
  std::array<double, 5> times{};
  for (double& time : times) {
    List list;
    for (int i = 0; i < n; ++i) {
      list.push_back(i);
    }

    // Заполнение списка остаётся за пределами замера.
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < n; ++i) {
      list.pop_back();
    }
    const auto stop = std::chrono::steady_clock::now();
    time = std::chrono::duration<double, std::micro>(stop - start).count();

    if (!list.empty()) {
      throw std::logic_error("После удаления список должен быть пуст");
    }
  }

  std::sort(times.begin(), times.end());
  return times[times.size() / 2];
}

int main() {
  SinglyLinkedList<int> single;
  single.push_front(2);
  single.push_front(5);
  single.push_back(3);

  std::cout << "Односвязный список: ";
  single.print(std::cout);
  std::cout << "\nМаксимум: " << single.max()
            << "\nЭлемент с индексом 2: " << single[2] << '\n';
  single[1] = 8;
  single.insert_after(single.find(8), 4);
  single.pop_back();
  single.pop_front();
  single.remove(4);
  std::cout << "После изменения и удалений: ";
  single.print(std::cout);
  std::cout << '\n';
  single.clear();

  DoublyLinkedList<std::string> both;
  both.push_front("один");
  both.push_back("два");
  both.push_back("один");
  both.insert_after(both.find("два"), "три");
  both.removeDuplicates();
  std::cout << "Двусвязный без дубликатов: ";
  both.print(std::cout);
  std::cout << "\nОбратный обход: ";
  both.printReverse(std::cout);

  const auto& view = both;
  std::cout << "\nПоследний по индексу: " << view[view.size() - 1]
            << "\nПрямой обход:";
  for (const auto& value : view) {
    std::cout << ' ' << value;
  }
  std::cout << '\n';

  both.erase(both.find("два"));
  std::cout << "После удаления из середины: ";
  both.print(std::cout);
  std::cout << '\n';

  try {
    std::cout << view[view.size()] << '\n';
  } catch (const std::out_of_range& error) {
    std::cout << "Ошибка: " << error.what() << '\n';
  }

  std::cout << std::fixed << std::setprecision(2);
  std::cout << "\nЧтение всех элементов по индексам, медиана 5 замеров, мкс\n";
  std::cout << "Размер | Односвязный | Двусвязный\n";
  for (int n : {1000, 3000, 6000}) {
    const double single_time = measureIndex<SinglyLinkedList<int>>(n);
    const double double_time = measureIndex<DoublyLinkedList<int>>(n);
    std::cout << n << " | " << single_time << " | " << double_time << '\n';
  }

  std::cout << "\nУдаление всех элементов с конца, медиана 5 замеров, мкс\n";
  std::cout << "Размер | Односвязный | Двусвязный\n";
  for (int n : {1000, 3000, 6000}) {
    const double single_time = measurePopBack<SinglyLinkedList<int>>(n);
    const double double_time = measurePopBack<DoublyLinkedList<int>>(n);
    std::cout << n << " | " << single_time << " | " << double_time << '\n';
  }
}
```

## 5. Результаты работы программы

Сборка и запуск:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp -o lab4
./lab4
```

![Сборка и запуск программы](result.png)


В каждом замере использовались списки с одинаковыми данными. Замерялось время чтения всех n элементов по индексам и время n удалений с конца. В таблицах вывода приведена медиана пяти замеров через `std::chrono::steady_clock`. Заполнение списков не входило в измеряемый интервал. Время может меняться от запуска к запуску.

При чтении всех индексов двусвязный список проходит от ближайшего края и делает меньше переходов. Для серии удалений разница сильнее: в односвязном списке каждый раз ищется предшественник хвоста, а в двусвязном он доступен через `prev`.

## 6. Анализ сложности

Пусть n — размер списка, i — корректный индекс. Стоимость сравнения, копирования и уничтожения отдельного элемента считаем постоянной, как для `int`.

| Операция | Односвязный список | Двусвязный список |
|---|---|---|
| Конструктор, `size`, `empty`, `begin`, `end` | Θ(1) | Θ(1) |
| Разыменование и шаг итератора | Θ(1) | Θ(1) |
| `push_front`, `push_back`, `pop_front` | Θ(1) | Θ(1) |
| `pop_back` | Θ(n) в худшем случае | Θ(1) |
| `insert_after` по известному итератору | Θ(1) | Θ(1) |
| `erase` по известному итератору | Θ(n) в худшем случае | Θ(1) |
| `find`, `remove` по значению | O(n) | O(n) |
| `max`, `clear`, деструктор, `print` | O(n) | O(n) |
| `printReverse` | — | Θ(n) |
| `removeDuplicates` | O(n²) | O(n²) |
| `operator[]` | Θ(1 + i) | Θ(1 + min(i, n − 1 − i)) |
| Чтение всех элементов по индексам | Θ(n²) | Θ(n²) |
| Удаление всех элементов с конца | Θ(n²) | Θ(n) |

Доступ по индексу в обоих списках в худшем случае требует Θ(n) времени. Двусвязный список сокращает путь до ближайшего края. Для полного последовательного обхода итераторами требуется Θ(n). Удаление дубликатов может выполнить n(n − 1)/2 сравнений, если все значения различны. Оно использует O(1) дополнительной памяти. Сами списки занимают Θ(n) памяти.

## 7. Ответы на контрольные вопросы

1. **Чем список отличается от динамического массива?** В массиве элементы размещены подряд, поэтому доступ по индексу постоянный. В списке узлы связаны указателями и могут находиться в разных местах памяти.
2. **Какие операции односвязного списка выполняются за O(1)?** Вставка и удаление в начале. При наличии `tail` вставка в конец тоже выполняется за O(1). Вставка после известного узла и чтение сохранённого размера также требуют постоянного времени.
3. **Почему удаление с конца односвязного списка занимает O(n)?** Хвост не хранит предыдущий узел. Чтобы назначить новый хвост, предшественник ищется проходом от головы.
4. **Что даёт указатель `tail`?** Позволяет обращаться к последнему узлу и добавлять после него за O(1).
5. **Чем двусвязный список отличается от односвязного?** Каждый узел двусвязного списка хранит и `next`, и `prev`, поэтому можно переходить в обе стороны.
6. **Какие операции быстрее в двусвязном списке?** Удаление последнего узла и удаление известного узла выполняются за O(1). Поиск узла по значению всё равно может потребовать O(n).
7. **Что такое `head` и `tail`?** Указатели на первый и последний узлы. В пустом списке оба равны `nullptr`.
8. **Как удалить узел из середины односвязного списка?** Найти предыдущий узел, перенаправить его `next` на следующий за удаляемым и освободить удаляемый узел.
9. **Как удалить узел из двусвязного списка?** Соединить предшественника и преемника, обновив оба указателя. Предшественник уже доступен через `prev`.
10. **Что произойдёт, если забыть обновить `tail`?** Он может остаться висячим указателем. Например, последующая вставка в конец обратится к освобождённому узлу.
11. **Как развернуть односвязный список?** Пройти по узлам с тремя указателями: предыдущим, текущим и следующим. Сохранять следующий узел и переворачивать текущую связь. Затем обновить голову и хвост.
12. **Как обнаружить цикл?** Алгоритмом Флойда. Один указатель движется по одному узлу за шаг, другой по два. Если они встретятся внутри списка, есть цикл.
13. **Когда лучше использовать список?** Когда много вставок и удалений по известным позициям и редко нужен числовой индекс. Массив удобен для индексного доступа и последовательного чтения соседних элементов в памяти.
14. **Какая дополнительная память нужна для узла?** Один указатель в односвязном списке, два в двусвязном. Также могут быть выравнивание и расходы выделения памяти.
15. **Почему индексный доступ стоит O(n)?** Адрес узла нельзя вычислить из индекса. До нужной позиции приходится идти по связям.

## 8. Вывод

Реализовал односвязный и двусвязный списки с итераторами, проверяемым индексным доступом и управлением памятью. Проверил изменение данных через индекс, удаление дубликатов и обработку выхода за границы. Измерения подтвердили преимущество двусвязного списка при удалении с конца в проведённом эксперименте.

[Git-репозиторий с лабораторными работами](https://github.com/magatem1984-glitch/algorithms-and-data-structures-2-course-)
