# Лабораторная работа № 8

## Двоичный поиск. Хеш-таблицы

**Вуз** — Северо-Кавказский федеральный университет  
**Направление** — Программная инженерия, 2 курс  
**Учебный год** — 2026/2027  
**Выполнил** — Темирханов Магомед Закриевич  
**Группа** — ПИЖ-б-о-25-1  
**Вариант** — 3  
**Язык программирования** — C++17

## 1. Цель работы

Реализовать поиск первого вхождения в отсортированном массиве и сравнить его с поиском в хеш-таблице.

## 2. Постановка задачи

Реализовать итеративный двоичный поиск первого вхождения для `int`. Реализовать хеш-таблицу `int → int` с квадратичным пробированием и методами `insert`, `find`, `remove`. Сравнить время поиска при N = 1 000, 10 000 и 100 000.

## 3. Теоретическая часть и идея решения

Двоичный поиск ищет левую границу среди всех значений, не меньших ключа. Хеш-таблица при коллизии проверяет ячейки `(h + i²) % m`. При удалении оставляется метка, чтобы поиск ключей, вставленных после коллизии, мог продолжиться.

## 4. Листинг программы

### `main.cpp`

```cpp
#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <optional>
#include <random>
#include <stdexcept>
#include <unordered_set>
#include <vector>

std::ptrdiff_t FirstOccurrence(const std::vector<int>& a, int key) {
  std::size_t left = 0;
  std::size_t right = a.size();
  // Сужаем диапазон до первой позиции, где a[i] >= key.
  while (left < right) {
    const std::size_t mid = left + (right - left) / 2;
    if (a[mid] < key) {
      left = mid + 1;
    } else {
      right = mid;
    }
  }
  if (left == a.size() || a[left] != key) {
    return -1;
  }
  return static_cast<std::ptrdiff_t>(left);
}

class HashTable {
 private:
  enum class State { kEmpty, kOccupied, kDeleted };

  struct Cell {
    int key = 0;
    int value = 0;
    State state = State::kEmpty;
  };

  struct Probe {
    std::size_t index;
    bool found;
  };

  std::vector<Cell> cells_;
  std::size_t filled_ = 0;
  std::size_t used_ = 0;

  static std::size_t NextPrime(std::size_t n) {
    n = std::max(n, std::size_t{3});
    const std::size_t limit = std::vector<Cell>{}.max_size();
    while (n <= limit) {
      std::size_t d = 2;
      while (d <= n / d && n % d != 0) {
        ++d;
      }
      if (d > n / d) {
        return n;
      }
      ++n;
    }
    throw std::length_error("Слишком большая ёмкость хеш-таблицы");
  }

  std::size_t Hash(int key) const {
    const long long size = static_cast<long long>(cells_.size());
    const long long rest = key % size;
    return static_cast<std::size_t>(rest < 0 ? rest + size : rest);
  }

  Probe FindSlot(int key) const {
    const std::size_t m = cells_.size();
    std::size_t index = Hash(key);
    std::size_t deleted = m;
    for (std::size_t i = 0; i <= m / 2; ++i) {
      const Cell& cell = cells_[index];
      if (cell.state == State::kEmpty) {
        return {deleted < m ? deleted : index, false};
      }
      if (cell.state == State::kOccupied && cell.key == key) {
        return {index, true};
      }
      if (cell.state == State::kDeleted && deleted == m) {
        deleted = index;
      }
      // Разность соседних квадратов (i+1)^2 - i^2 равна 2i+1.
      index = (index + 2 * i + 1) % m;
    }
    throw std::logic_error("Не найдена свободная ячейка");
  }

  void InsertAt(std::size_t index, int key, int value) {
    if (cells_[index].state == State::kEmpty) {
      ++used_;
    }
    cells_[index] = {key, value, State::kOccupied};
    ++filled_;
  }

  void Rebuild(std::size_t capacity) {
    HashTable next(capacity);
    for (const Cell& cell : cells_) {
      if (cell.state == State::kOccupied) {
        next.InsertAt(next.FindSlot(cell.key).index, cell.key, cell.value);
      }
    }
    cells_.swap(next.cells_);
    filled_ = next.filled_;
    used_ = next.used_;
  }

 public:
  explicit HashTable(std::size_t capacity = 11)
      : cells_(NextPrime(capacity)) {
  }

  void insert(int key, int value) {
    Probe position = FindSlot(key);
    if (position.found) {
      cells_[position.index].value = value;
      return;
    }
    const std::size_t half = cells_.size() / 2;
    if (used_ >= half) {
      // При большом числе меток удаления достаточно очистить таблицу.
      const bool grow = filled_ >= half / 2;
      if (grow && cells_.size() > (cells_.max_size() - 1) / 2) {
        throw std::length_error("Хеш-таблицу нельзя расширить");
      }
      Rebuild(grow ? 2 * cells_.size() + 1 : cells_.size());
      position = FindSlot(key);
    }
    InsertAt(position.index, key, value);
  }

  std::optional<int> find(int key) const {
    const auto [index, found] = FindSlot(key);
    if (!found) {
      return std::nullopt;
    }
    return cells_[index].value;
  }

  bool remove(int key) {
    const auto [index, found] = FindSlot(key);
    if (!found) {
      return false;
    }
    cells_[index].state = State::kDeleted;
    --filled_;
    return true;
  }
};

template <typename Search>
double Measure(Search search, const std::vector<int>& queries, int expected) {
  std::array<double, 5> times{};
  for (double& time : times) {
    int found = 0;
    const auto start = std::chrono::steady_clock::now();
    for (int key : queries) {
      found += search(key);
    }
    const auto stop = std::chrono::steady_clock::now();
    if (found != expected) {
      throw std::logic_error("Результаты поиска не совпали");
    }
    time = std::chrono::duration<double, std::micro>(stop - start).count();
  }
  std::sort(times.begin(), times.end());
  return times[times.size() / 2];
}

int main() {
  const std::vector<int> duplicates{-2, 1, 1, 1, 9};
  std::cout << "Первое вхождение 1: " << FirstOccurrence(duplicates, 1)
            << "\nОтсутствующее число: " << FirstOccurrence(duplicates, 4)
            << "\nПустой массив: " << FirstOccurrence({}, 7) << '\n';
  HashTable example;
  example.insert(1, 10);
  example.insert(12, 20);
  example.insert(-10, 30);
  example.remove(1);
  example.insert(12, 25);
  std::cout << "После коллизий и удаления: 12 -> " << example.find(12).value()
            << ", -10 -> " << example.find(-10).value()
            << ", ключ 1 найден: " << (example.find(1) ? "да" : "нет")
            << '\n';

  std::mt19937 generator(42);
  std::cout << "\n20000 запросов, медиана пяти замеров, мкс\n";
  std::cout << "n | Найдено | Двоичный поиск | Хеш-таблица\n";
  std::cout << std::fixed << std::setprecision(2);
  for (int n : {1000, 10000, 100000}) {
    HashTable table(3ULL * n);
    std::unordered_set<int> unique;
    std::uniform_int_distribution<int> random_key(1, 1000000000);
    std::vector<int> values;
    values.reserve(n);
    while (values.size() < static_cast<std::size_t>(n)) {
      const int key = random_key(generator);
      if (unique.insert(key).second) {
        values.push_back(key);
        table.insert(key, key);
      }
    }
    std::sort(values.begin(), values.end());
    std::uniform_int_distribution<int> distribution(0, n - 1);
    std::vector<int> queries(20000);
    for (std::size_t i = 0; i < queries.size(); ++i) {
      const int key = values[distribution(generator)];
      queries[i] = i % 2 == 0 ? key : -key;
    }
    const int expected = static_cast<int>(queries.size() / 2);
    const double binary = Measure([&](int key) {
      return FirstOccurrence(values, key) != -1;
    }, queries, expected);
    const double hashing = Measure([&](int key) {
      return table.find(key).has_value();
    }, queries, expected);
    std::cout << n << " | " << expected << " | " << binary << " | " << hashing
              << '\n';
  }
  return 0;
}
```

## 5. Результаты работы

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp -o lab8
./lab8
```

![Сборка и запуск программы](result.png)

В массиве `[-2, 1, 1, 1, 9]` первое вхождение 1 — индекс 1. Отсутствующее значение и пустой массив дают −1. Ключи 1, 12 и −10 дают одинаковый начальный хеш при ёмкости 11. После удаления 1 остальные записи по-прежнему находятся, а значение 12 обновляется до 25. В таблице указана медиана пяти запусков в микросекундах.

| n | Найдено | Двоичный поиск | Хеш-таблица |
| --- | --- | --- | --- |
| 1000 | 10000 | 602.68 | 95.97 |
| 10000 | 10000 | 759.43 | 112.42 |
| 100000 | 10000 | 1116.47 | 101.14 |

На выбранных случайных ключах и при невысокой загрузке хеш-таблица выполнила запросы быстрее. Замер не включает построение таблицы и не означает, что поиск останется константным при неблагоприятных коллизиях.

Дополнительно сверены 18 000 операций с `std::unordered_map`. Проверены отрицательные ключи, обновление записей, удаление и повторная вставка, а также отказ при запросе заведомо слишком большой ёмкости.

## 6. Анализ сложности

| Операция | Время | Дополнительная память |
|---|---|---|
| Поиск первого вхождения | O(log n) | O(1) |
| `find`, `remove` | O(1) ожидаемо при хороших хешах; O(m) в худшем случае | O(1) |
| `insert` | O(1) ожидаемо амортизированно при хороших хешах; при перестройке дороже | O(1) без перестройки |
| Перестройка | O(m + m′) ожидаемо после выбора новой ёмкости; при плотных коллизиях перенос может быть квадратичным | O(m′) |

Здесь m — размер старой таблицы, m′ — новой. Поиск простого размера выполняет проверки делителей до корня для кандидатов. При простом нечётном m значения i² различны по модулю m на интервале от 0 до (m − 1)/2. Поскольку ячеек, которые использовались, не больше ⌊m/2⌋, последовательность проб содержит хотя бы одну пустую ячейку.

## 7. Ответы на контрольные вопросы

1. Нужен массив, отсортированный по тому же правилу сравнения, которое используется в поиске.
2. O(log n), потому что на каждом шаге остаётся примерно половина предыдущего диапазона.
3. Итеративная версия обновляет границы в цикле. Рекурсивная передаёт новую пару границ в следующий вызов и использует стек вызовов.
4. Сумма left + right может переполниться. Используется left + (right − left) / 2.
5. Таблица связывает ключ со значением. Нужны массив ячеек или бакетов, хеш-функция и способ обработки коллизий.
6. Хеш должен вычисляться быстро и одинаково для одинаковых ключей. Желательно равномерно распределять ключи по таблице.
7. Коллизия возникает, когда разные ключи дают одну начальную позицию. Её обрабатывают цепочками или пробированием.
8. В методе цепочек у каждого бакета есть список записей. При открытой адресации все записи находятся в общей таблице, а позиция ищется последовательностью проб.
9. Первичная кластеризация — появление длинных плотных участков при линейном пробировании. Вторичная — одинаковый маршрут проб у ключей с одинаковым начальным хешем, что возможно и при квадратичном пробировании.
10. При хороших хешах и контролируемой загрузке поиск, вставка и удаление ожидаемо O(1), вставка при росте амортизируется. В худшем случае может потребоваться линейный проход по ёмкости даже без перестройки.
11. Двоичный поиск удобен для готового отсортированного массива и запросов границ. Хеш-таблица удобна для словаря с частыми запросами по точному ключу.
12. Коэффициент загрузки — отношение живых записей к ёмкости. При открытой адресации следят также за метками удаления, поскольку они удлиняют поиск.
13. Нужно создать таблицу новой ёмкости и заново вставить живые записи с учётом нового размера. Метки удаления не переносятся.
14. Размер выбирают с запасом по загрузке. Для этого квадратичного пробирования нечётный простой размер даёт более половины различных проб.
15. Можно накапливать h = (h · p + код символа) по модулю M, последовательно обрабатывая символы. Результат затем преобразуется в индекс бакета.

## 8. Что объяснить на защите

- **`FirstOccurrence`.** Если середина меньше ключа, выбрасываю левую половину. Иначе оставляю середину правой границей. В конце отдельно проверяю равенство и возвращаю индекс или −1.
- **`FindSlot` и `InsertAt`.** В таблице различаю пустую, занятую и удалённую ячейки. Один проход возвращает индекс найденного ключа или место для вставки. При поиске метка удаления не останавливает проход. Для вставки запоминаю первую такую метку. Если таблицу перестроил, ищу позицию снова уже в новом массиве. Шаг квадратичного пробирования увеличивается на нечётные числа.
- **`insert` и `Rebuild`.** Уже существующий ключ обновляю. Перед добавлением слежу за числом занятых ячеек вместе с метками удаления. Если оно достигает половины, перестраиваю таблицу. При необходимости увеличиваю её размер до подходящего простого числа. Перед ростом проверяю, что новый размер представим.
- **`Measure`.** Обе реализации получают одинаковые 20 000 запросов. Половина запросов успешна. Подготовка данных не входит во время поиска.

## 9. Вывод

Реализовал поиск первого вхождения и открытую адресацию с квадратичными пробами. Проверил дубликаты, отсутствие ключей, коллизии и удаление. Сравнил время на одном наборе запросов.

[Git-репозиторий с лабораторными работами](https://github.com/magatem1984-glitch/algorithms-and-data-structures-2-course-)
