# Лабораторная работа № 13

## Алгоритмы Прима и Краскала. Минимальное остовное дерево

**Вуз** — Северо-Кавказский федеральный университет  
**Дисциплина** — Алгоритмы и структуры данных  
**Направление** — Программная инженерия, 2 курс  
**Учебный год** — 2026/2027  
**Выполнил** — Темирханов Магомед Закриевич  
**Группа** — ПИЖ-б-о-25-1  
**Вариант** — 3  
**Язык программирования** — C++17

## Цель работы

Построить минимальное остовное дерево двумя способами и применить его к задаче о соединении городов.

## Постановка задачи

По варианту 3 реализовать Прима без приоритетной очереди с восстановлением дерева. Для Краскала отсортировать дороги по весу и проверить связность. Если соединить все города нельзя, вывести компоненты. Сравнить работу программ на плотных и разреженных графах.

## Идея решения

Прим хранит для каждого города стоимость самого дешёвого ребра, которым его можно соединить с уже построенной частью дерева. На каждом шаге линейным поиском выбираю новый город. Родитель показывает, какую дорогу добавить. Если подходящих дорог больше нет, начинаю следующую компоненту.

Краскал перебирает дороги от дешёвых к дорогим. DSU показывает, принадлежат ли концы ребра одной группе. Если группы разные, добавляю дорогу и объединяю их. DSU сжимает пути к корням и присоединяет меньшую группу к большей. После обхода число выбранных дорог показывает, получено дерево или лес.

## Листинг программы

### main.cpp

```cpp
#include <algorithm>
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

using Weight = long long;
using Matrix = std::vector<std::vector<Weight>>;
constexpr Weight kNoRoad = std::numeric_limits<Weight>::max();

struct Road {
  int from;
  int to;
  int cost;
};

struct Network {
  int cities;
  std::vector<Road> roads;

  Matrix MakeMatrix() const {
    Matrix matrix(cities, std::vector<Weight>(cities, kNoRoad));
    for (const Road& road : roads) {
      auto& cost = matrix[road.from][road.to];
      cost = std::min(cost, static_cast<Weight>(road.cost));
      matrix[road.to][road.from] = cost;
    }
    return matrix;
  }
};

struct Forest {
  std::vector<Road> roads;
  Weight cost = 0;

  void Add(Road road) {
    roads.push_back(road);
    cost += road.cost;
  }

  bool IsConnected(int cities) const {
    return static_cast<int>(roads.size()) == cities - 1;
  }
};

class DisjointSets {
 public:
  explicit DisjointSets(int size) : parent_(size), size_(size, 1) {
    std::iota(parent_.begin(), parent_.end(), 0);
  }

  int Find(int v) {
    if (parent_[v] != v) {
      parent_[v] = Find(parent_[v]);
    }
    return parent_[v];
  }

  bool Merge(int a, int b) {
    a = Find(a);
    b = Find(b);
    if (a == b) {
      return false;
    }
    if (size_[a] < size_[b]) {
      std::swap(a, b);
    }
    parent_[b] = a;
    size_[a] += size_[b];
    return true;
  }

 private:
  std::vector<int> parent_;
  std::vector<int> size_;
};

Forest Prim(const Matrix& matrix) {
  const int cities = static_cast<int>(matrix.size());
  std::vector<Weight> best(cities, kNoRoad);
  std::vector<int> parent(cities, -1);
  std::vector<bool> used(cities, false);
  Forest result;

  for (int step = 0; step < cities; ++step) {
    int city = -1;
    for (int v = 0; v < cities; ++v) {
      if (!used[v] && (city == -1 || best[v] < best[city])) {
        city = v;
      }
    }

    // Если доступного ребра нет, начинаем новую компоненту леса.
    if (parent[city] != -1) {
      result.Add({parent[city], city, static_cast<int>(best[city])});
    }
    used[city] = true;
    for (int v = 0; v < cities; ++v) {
      if (!used[v] && matrix[city][v] < best[v]) {
        best[v] = matrix[city][v];
        parent[v] = city;
      }
    }
  }
  return result;
}

Forest Kruskal(const Network& network) {
  std::vector<Road> roads = network.roads;
  std::sort(roads.begin(), roads.end(), [](const Road& a, const Road& b) {
    return a.cost < b.cost;
  });

  DisjointSets sets(network.cities);
  Forest result;
  for (const Road& road : roads) {
    if (sets.Merge(road.from, road.to)) {
      result.Add(road);
      if (result.IsConnected(network.cities)) {
        break;
      }
    }
  }
  return result;
}

Network ReadNetwork() {
  int cities;
  int count;
  std::cout << "Введите число городов и дорог:\n";
  if (!(std::cin >> cities >> count) || cities < 1 || count < 0) {
    throw std::invalid_argument("Неверное число городов или дорог");
  }
  Network network{cities, {}};
  std::cout << "Введите дороги (город город стоимость), нумерация с 1:\n";
  for (int i = 0; i < count; ++i) {
    int from;
    int to;
    int cost;
    if (!(std::cin >> from >> to >> cost) || from < 1 || from > cities ||
        to < 1 || to > cities) {
      throw std::invalid_argument("Неверные данные дороги");
    }
    network.roads.push_back({from - 1, to - 1, cost});
  }
  return network;
}

void PrintRoads(const Forest& result) {
  for (const Road& road : result.roads) {
    std::cout << road.from + 1 << " - " << road.to + 1 << " (" << road.cost
              << ")\n";
  }
}

void PrintComponents(int cities, const Forest& result) {
  DisjointSets sets(cities);
  for (const Road& road : result.roads) {
    sets.Merge(road.from, road.to);
  }
  std::vector<std::vector<int>> components(cities);
  for (int v = 0; v < cities; ++v) {
    components[sets.Find(v)].push_back(v + 1);
  }
  std::sort(components.begin(), components.end());
  std::cout << "Компоненты связности:\n";
  for (const auto& group : components) {
    if (!group.empty()) {
      for (int city : group) {
        std::cout << city << ' ';
      }
      std::cout << '\n';
    }
  }
}

Network MakeNetwork(int cities, bool dense, std::mt19937& random) {
  Network network{cities, {}};
  std::uniform_int_distribution<int> cost(1, 500);
  // Цепочка гарантирует связность при любой плотности.
  for (int v = 1; v < cities; ++v) {
    network.roads.push_back({v - 1, v, cost(random)});
  }
  std::bernoulli_distribution has_road(dense ? 0.6 : 4.0 / cities);
  for (int from = 0; from < cities; ++from) {
    for (int to = from + 2; to < cities; ++to) {
      if (has_road(random)) {
        network.roads.push_back({from, to, cost(random)});
      }
    }
  }
  return network;
}

template <typename Run>
double MedianTime(Run run) {
  using Clock = std::chrono::steady_clock;
  std::array<double, 7> times{};
  volatile Weight cost = 0;
  for (double& time : times) {
    const auto start = Clock::now();
    const Weight current = run().cost;
    const auto finish = Clock::now();
    cost = current;
    time = std::chrono::duration<double, std::micro>(finish - start).count();
  }
  static_cast<void>(cost);
  std::sort(times.begin(), times.end());
  return times[times.size() / 2];
}

bool CompareAlgorithms() {
  std::mt19937 random(42);
  std::cout << "\nМедиана семи замеров, мкс\n"
            << "Граф | V | E | Прим | Краскал\n"
            << std::fixed << std::setprecision(2);
  for (int size : {30, 100, 250}) {
    for (bool dense : {false, true}) {
      const auto network = MakeNetwork(size, dense, random);
      const auto matrix = network.MakeMatrix();
      if (Prim(matrix).cost != Kruskal(network).cost) {
        return false;
      }
      const double prim = MedianTime([&] { return Prim(matrix); });
      const double kruskal = MedianTime([&] { return Kruskal(network); });
      std::cout << (dense ? "Плотный" : "Разреженный") << " | " << size
                << " | " << network.roads.size() << " | " << prim << " | "
                << kruskal << '\n';
    }
  }
  return true;
}

int main() {
  try {
    const Network network = ReadNetwork();
    const Forest prim = Prim(network.MakeMatrix());
    const Forest kruskal = Kruskal(network);
    if (prim.cost != kruskal.cost || prim.roads.size() != kruskal.roads.size()) {
      throw std::logic_error("Результаты алгоритмов не совпали");
    }
    if (kruskal.IsConnected(network.cities)) {
      std::cout << "Минимальная стоимость: " << kruskal.cost << '\n';
      std::cout << "Дороги для строительства (Краскал):\n";
      PrintRoads(kruskal);
      std::cout << "Рёбра дерева Прима:\n";
      PrintRoads(prim);
    } else {
      std::cout << "Соединить все города невозможно. Граф несвязный.\n";
      PrintComponents(network.cities, kruskal);
    }
    if (!CompareAlgorithms()) {
      throw std::logic_error("Вес построенных деревьев в замерах не совпал");
    }
  } catch (const std::exception& error) {
    std::cerr << "Ошибка: " << error.what() << '\n';
    return 1;
  }
}
```

## Запуск и проверка

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp -o lab13
./lab13
```

Города из примера методички `A–F` пронумерованы от 1 до 6. В каждой строке задаются два конца дороги и стоимость.

```text
6 7
1 2 4
1 3 3
2 3 2
2 4 2
3 5 3
4 5 5
5 6 5
```

```text
Введите число городов и дорог:
Введите дороги (город город стоимость), нумерация с 1:
Минимальная стоимость: 15
Дороги для строительства (Краскал):
2 - 3 (2)
2 - 4 (2)
1 - 3 (3)
3 - 5 (3)
5 - 6 (5)
Рёбра дерева Прима:
1 - 3 (3)
3 - 2 (2)
2 - 4 (2)
3 - 5 (3)
5 - 6 (5)
```

Указанные в примере методички пять дорог стоят `2 + 2 + 3 + 3 + 5 = 15`. Программа получила этот вес обоими способами.

### Несвязный граф

Ввод

```text
5 2
1 2 4
3 4 7
```

Вывод

```text
Введите число городов и дорог:
Введите дороги (город город стоимость), нумерация с 1:
Соединить все города невозможно. Граф несвязный.
Компоненты связности:
1 2
3 4
5
```

Город 5 изолирован. В этом случае вывести одно остовное дерево для всех городов невозможно.

## Сравнение производительности

Медиана семи замеров, мкс. Графы связны благодаря цепочке между всеми городами. Дополнительные дороги добавляются со случайными весами. Генерация графа и подготовка матрицы выполняются до измерения. Время сортировки рёбер входит в замер Краскала.

| Граф | V | E | Прим | Краскал |
| --- | --- | --- | --- | --- |
| Разреженный | 30 | 82 | 2.33 | 0.70 |
| Плотный | 30 | 300 | 2.34 | 2.48 |
| Разреженный | 100 | 294 | 21.52 | 2.72 |
| Плотный | 100 | 3007 | 22.04 | 28.40 |
| Разреженный | 250 | 700 | 139.94 | 7.12 |
| Плотный | 250 | 18764 | 147.15 | 637.62 |

Прим с матрицей выполняется за `O(V²)` и требует `O(V²)` памяти вместе с матрицей. Краскал со списком рёбер и DSU занимает `O(V + E log E)` времени и `O(V + E)` памяти. Основные затраты Краскала — сортировка списка. В этих замерах Краскал быстрее на разреженных графах, а Прим — на плотных.

## Контрольные вопросы

1. **Что такое MST?** Остовное дерево связного взвешенного неориентированного графа с минимальной суммой весов рёбер.
2. **Какие свойства имеет MST?** Оно охватывает все вершины, содержит `V−1` рёбер и не содержит циклов. При попарно различных весах оно единственно.
3. **Как работает Прим?** Добавляет самое дешёвое ребро между уже выбранными вершинами и остальными.
4. **Сложность Прима на матрице.** `O(V²)`.
5. **Сложность Прима с очередью.** С двоичной кучей и списком смежности — `O((V + E) log V)` для простого графа.
6. **Как работает Краскал?** Сортирует рёбра по весу и добавляет очередное, если оно соединяет разные компоненты.
7. **Что такое DSU?** Структура для поиска представителя множества и объединения множеств. Краскал с её помощью проверяет, не замкнёт ли ребро цикл.
8. **Сложность Краскала.** `O(V + E log E)` при сортировке сравнением и DSU с обеими оптимизациями.
9. **Когда выгоден Прим?** Матричная версия удобна на плотных графах, где нужно обработать много рёбер.
10. **Когда выгоден Краскал?** На разреженном графе, особенно когда данные уже заданы списком дорог.
11. **Как проверить минимальность?** Для каждого ребра вне дерева сравнить его вес с максимальным весом на пути между его концами в дереве. Если внешнее ребро дешевле, замена уменьшит суммарный вес.
12. **Что даёт несвязный граф?** Минимальный остовный лес. Каждая компонента имеет своё дерево.
13. **Как найти максимальное остовное дерево?** В Приме выбирать самое тяжёлое допустимое ребро, в Краскале сортировать рёбра по убыванию.
14. **Где применяются MST?** При проектировании сетей связи, дорог и других соединений с минимальной суммарной стоимостью.
15. **Как получить следующий вес остова?** Рассматривать добавление каждого ребра вне остова и удаление ребра образовавшегося цикла. Если требуется строго больший вес, брать минимальное положительное увеличение. При равных весах может существовать другое дерево той же стоимости.

## Вывод

Прим и Краскал нашли общую минимальную стоимость 15 и восстановили дороги. На несвязном графе программа вывела три компоненты.

## Репозиторий

[Алгоритмы и структуры данных](https://github.com/magatem1984-glitch/algorithms-and-data-structures-2-course-)
