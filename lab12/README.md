# Лабораторная работа № 12

## Алгоритм Дейкстры. Алгоритм Флойда–Уоршелла

**Вуз** — Северо-Кавказский федеральный университет  
**Дисциплина** — Алгоритмы и структуры данных  
**Направление** — Программная инженерия, 2 курс  
**Учебный год** — 2026/2027  
**Выполнил** — Темирханов Магомед Закриевич  
**Группа** — ПИЖ-б-о-25-1  
**Вариант** — 3  
**Язык программирования** — C++17

## Цель работы

Реализовать два алгоритма поиска кратчайших путей, проверить восстановление путей и сравнить время работы.

## Постановка задачи

Для варианта 3 реализовать Дейкстру без приоритетной очереди на ориентированном графе. Реализовать Флойда–Уоршелла с восстановлением путей на неориентированном графе. Сравнить расстояния на одном случайном графе из 20 вершин и измерить время при `V = 10, 20, 50, 100`.

## Идея решения

Дейкстра хранит текущие длины путей из одной вершины. На каждом шаге линейным поиском выбираю ещё не обработанную вершину с минимальным расстоянием. Затем пробую улучшить расстояния через её исходящие рёбра. При улучшении запоминаю предка. Если остались только вершины с бесконечным расстоянием, обход закончен.

Флойд–Уоршелл хранит расстояния для всех пар. На шаге с номером `k` проверяю, даёт ли путь через `k` более короткий результат. Чтобы восстановить путь, храню следующую вершину для каждой пары. Отрицательный элемент на диагонали показывает, что вершина может вернуться к себе по маршруту отрицательного веса. Для пары, у которой на маршруте доступен такой цикл, конечного минимума нет.

В варианте Флойд–Уоршелл проверяется на неориентированном графе. Отрицательное ребро отдельно проверяю на ориентированном примере. В неориентированном графе по одному отрицательному ребру можно пройти туда и обратно, уменьшая вес маршрута.

## Листинг программы

### main.cpp

```cpp
#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

using Distance = long long;
using Matrix = std::vector<std::vector<Distance>>;
constexpr Distance kInfinity = std::numeric_limits<Distance>::max() / 4;

Matrix MakeMatrix(int size) {
  Matrix graph(size, std::vector<Distance>(size, kInfinity));
  for (int i = 0; i < size; ++i) {
    graph[i][i] = 0;
  }
  return graph;
}

struct DijkstraResult {
  std::vector<Distance> distance;
  std::vector<int> parent;
};

DijkstraResult Dijkstra(const Matrix& graph, int start) {
  const int size = static_cast<int>(graph.size());
  for (const auto& row : graph) {
    if (std::any_of(row.begin(), row.end(), [](Distance weight) {
          return weight < 0;
        })) {
      throw std::invalid_argument("Дейкстра требует неотрицательных весов");
    }
  }

  DijkstraResult result{std::vector<Distance>(size, kInfinity),
                        std::vector<int>(size, -1)};
  std::vector<bool> used(size, false);
  result.distance[start] = 0;
  for (int i = 0; i < size; ++i) {
    int v = -1;
    for (int j = 0; j < size; ++j) {
      if (!used[j] && (v == -1 || result.distance[j] < result.distance[v])) {
        v = j;
      }
    }
    if (v == -1 || result.distance[v] == kInfinity) {
      break;
    }
    used[v] = true;

    for (int to = 0; to < size; ++to) {
      if (graph[v][to] == kInfinity) {
        continue;
      }
      const Distance candidate = result.distance[v] + graph[v][to];
      if (candidate < result.distance[to]) {
        result.distance[to] = candidate;
        result.parent[to] = v;
      }
    }
  }
  return result;
}

struct FloydResult {
  Matrix distance;
  std::vector<std::vector<int>> next;
};

FloydResult FloydWarshall(const Matrix& graph) {
  const int size = static_cast<int>(graph.size());
  FloydResult result{graph, std::vector<std::vector<int>>(
                                size, std::vector<int>(size, -1))};
  for (int from = 0; from < size; ++from) {
    for (int to = 0; to < size; ++to) {
      if (graph[from][to] != kInfinity) {
        result.next[from][to] = to;
      }
    }
  }

  // Внешний цикл разрешает использовать k как промежуточную вершину.
  for (int k = 0; k < size; ++k) {
    for (int from = 0; from < size; ++from) {
      if (result.distance[from][k] == kInfinity) {
        continue;
      }
      for (int to = 0; to < size; ++to) {
        if (result.distance[k][to] == kInfinity) {
          continue;
        }
        const Distance candidate = std::max(
            -kInfinity, result.distance[from][k] + result.distance[k][to]);
        if (candidate < result.distance[from][to]) {
          result.distance[from][to] = candidate;
          result.next[from][to] = result.next[from][k];
        }
      }
    }
  }
  return result;
}

bool HasNegativeCycle(const FloydResult& result) {
  for (std::size_t v = 0; v < result.distance.size(); ++v) {
    if (result.distance[v][v] < 0) {
      return true;
    }
  }
  return false;
}

bool AffectedByCycle(const FloydResult& result, int start, int end) {
  for (std::size_t v = 0; v < result.distance.size(); ++v) {
    if (result.distance[v][v] < 0 &&
        result.distance[start][v] != kInfinity &&
        result.distance[v][end] != kInfinity) {
      return true;
    }
  }
  return false;
}

std::vector<int> RestoreDijkstra(const DijkstraResult& result, int end) {
  if (result.distance[end] == kInfinity) {
    return {};
  }
  std::vector<int> path;
  for (int v = end; v != -1; v = result.parent[v]) {
    path.push_back(v);
  }
  std::reverse(path.begin(), path.end());
  return path;
}

std::vector<int> RestoreFloyd(const FloydResult& result, int start, int end) {
  if (result.next[start][end] == -1 || AffectedByCycle(result, start, end)) {
    return {};
  }
  std::vector<int> path{start};
  while (path.back() != end) {
    path.push_back(result.next[path.back()][end]);
  }
  return path;
}

void PrintDistance(Distance distance) {
  if (distance == kInfinity) {
    std::cout << "∞";
  } else {
    std::cout << distance;
  }
}

void PrintPath(const std::vector<int>& path, Distance distance) {
  if (path.empty()) {
    std::cout << "пути нет\n";
    return;
  }
  std::cout << path.front();
  for (std::size_t i = 1; i < path.size(); ++i) {
    std::cout << " -> " << path[i];
  }
  std::cout << ", вес " << distance << '\n';
}

Matrix MakeRandomGraph(int size, std::mt19937& random) {
  Matrix graph = MakeMatrix(size);
  std::bernoulli_distribution has_edge(0.35);
  std::uniform_int_distribution<int> weight(1, 50);
  for (int from = 0; from < size; ++from) {
    for (int to = 0; to < size; ++to) {
      if (from != to && has_edge(random)) {
        graph[from][to] = weight(random);
      }
    }
  }
  return graph;
}

template <typename Run>
double MedianTime(Run run) {
  using Clock = std::chrono::steady_clock;
  std::array<double, 7> times{};
  volatile Distance result = 0;
  for (double& time : times) {
    const auto start = Clock::now();
    const Distance distance = run();
    const auto finish = Clock::now();
    result = distance;
    time = std::chrono::duration<double, std::micro>(finish - start).count();
  }
  static_cast<void>(result);
  std::sort(times.begin(), times.end());
  return times[times.size() / 2];
}

int main() {
  Matrix directed = MakeMatrix(5);
  directed[0][1] = 7;
  directed[0][2] = 2;
  directed[2][1] = 1;
  directed[1][3] = 3;
  const auto dijkstra = Dijkstra(directed, 0);
  std::cout << "Дейкстра, ориентированный граф, путь 0 -> 3: ";
  PrintPath(RestoreDijkstra(dijkstra, 3), dijkstra.distance[3]);
  std::cout << "Путь 0 -> 4: ";
  PrintPath(RestoreDijkstra(dijkstra, 4), dijkstra.distance[4]);

  Matrix undirected = directed;
  undirected[1][0] = directed[0][1];
  undirected[2][0] = directed[0][2];
  undirected[1][2] = directed[2][1];
  undirected[3][1] = directed[1][3];
  const auto floyd = FloydWarshall(undirected);
  std::cout << "Флойд-Уоршелл, неориентированный граф, матрица:\n";
  for (const auto& row : floyd.distance) {
    for (Distance value : row) {
      PrintDistance(value);
      std::cout << ' ';
    }
    std::cout << '\n';
  }
  std::cout << "Путь 3 -> 0: ";
  PrintPath(RestoreFloyd(floyd, 3, 0), floyd.distance[3][0]);

  Matrix negative = MakeMatrix(3);
  negative[0][1] = 4;
  negative[1][2] = -2;
  negative[0][2] = 9;
  const auto without_cycle = FloydWarshall(negative);
  std::cout << "Граф с отрицательным ребром, путь 0 -> 2: ";
  PrintPath(RestoreFloyd(without_cycle, 0, 2), without_cycle.distance[0][2]);
  negative[2][0] = -3;
  const auto with_cycle = FloydWarshall(negative);
  std::cout << "Отрицательный цикл обнаружен: "
            << (HasNegativeCycle(with_cycle) ? "да" : "нет") << '\n';
  if (AffectedByCycle(with_cycle, 0, 2)) {
    std::cout << "Для пары 0 -> 2 конечного кратчайшего пути нет.\n";
  }

  std::mt19937 random(42);
  std::cout << "\nМедиана семи замеров, мкс\n"
            << "V | Дейкстра | Флойд-Уоршелл\n"
            << std::fixed << std::setprecision(2);
  for (int size : {10, 20, 50, 100}) {
    const Matrix graph = MakeRandomGraph(size, random);
    const int start = std::uniform_int_distribution<int>(0, size - 1)(random);
    const auto from_start = Dijkstra(graph, start);
    const auto all = FloydWarshall(graph);
    if (from_start.distance != all.distance[start]) {
      std::cerr << "Расстояния алгоритмов не совпали\n";
      return 1;
    }
    const int end = (start + 1) % size;
    const double dijkstra_time = MedianTime([&] {
      return Dijkstra(graph, start).distance[end];
    });
    const double floyd_time = MedianTime([&] {
      return FloydWarshall(graph).distance[start][end];
    });
    std::cout << size << " | " << dijkstra_time << " | " << floyd_time << '\n';
    if (size == 20) {
      std::cout << "V=20, старт " << start
                << ": совпали все 20 расстояний. Пара " << start << " -> "
                << end << ", расстояние ";
      PrintDistance(from_start.distance[end]);
      std::cout << '\n';
    }
  }
}
```

## Запуск и результат

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp -o lab12
./lab12
```

```text
Дейкстра, ориентированный граф, путь 0 -> 3: 0 -> 2 -> 1 -> 3, вес 6
Путь 0 -> 4: пути нет
Флойд-Уоршелл, неориентированный граф, матрица:
0 3 2 6 ∞
3 0 1 3 ∞
2 1 0 4 ∞
6 3 4 0 ∞
∞ ∞ ∞ ∞ 0
Путь 3 -> 0: 3 -> 1 -> 2 -> 0, вес 6
Граф с отрицательным ребром, путь 0 -> 2: 0 -> 1 -> 2, вес 2
Отрицательный цикл обнаружен: да
Для пары 0 -> 2 конечного кратчайшего пути нет.

Медиана семи замеров, мкс
V | Дейкстра | Флойд-Уоршелл
10 | 0.31 | 1.27
20 | 0.96 | 7.69
V=20, старт 15: совпали все 20 расстояний. Пара 15 -> 16, расстояние 37
50 | 5.92 | 138.23
100 | 24.53 | 1386.32
```

## Анализ производительности

Программа генерирует одни и те же матрицы для обоих алгоритмов и сверяет все расстояния от выбранной стартовой вершины. Генерация исключена из замеров. В таблице приведена медиана семи запусков на каждом размере.

| V | Дейкстра | Флойд–Уоршелл |
| --- | --- | --- |
| 10 | 0.31 | 1.27 |
| 20 | 0.96 | 7.69 |
| 50 | 5.92 | 138.23 |
| 100 | 24.53 | 1386.32 |

![Время Дейкстры и Флойда–Уоршелла](time.svg)

Дейкстра на матрице занимает `O(V²)` времени и `O(V)` дополнительной памяти. Флойд–Уоршелл занимает `O(V³)` времени и `O(V²)` памяти для расстояний и восстановления путей. Матрица исходного графа в обоих случаях занимает `O(V²)`.

По замерам время Флойда–Уоршелла росло быстрее. Он решает задачу сразу для всех пар, а измеренная Дейкстра — для одной стартовой вершины. Для сравнения двух способов решения задачи «все пары» Дейкстру нужно запускать из каждой вершины.

## Контрольные вопросы

1. **Условия для Дейкстры.** Веса рёбер должны быть неотрицательными.
2. **Почему мешают отрицательные веса?** Обработанная вершина может получить более короткий путь позже через отрицательное ребро. Тогда предположение, что её расстояние уже окончательное, нарушается.
3. **Сложность с приоритетной очередью.** Для простого графа со списками смежности и двоичной кучей — `O((V + E) log V)`.
4. **Идея Флойда–Уоршелла.** По очереди разрешать использовать каждую вершину в качестве промежуточной и обновлять расстояния между парами.
5. **Сложность Флойда–Уоршелла.** `O(V³)` по времени.
6. **Как обнаруживается отрицательный цикл?** После вычислений проверяется условие `dist[v][v] < 0` хотя бы для одной вершины.
7. **Когда лучше Дейкстра?** Когда нужны расстояния от одной или нескольких стартовых вершин и все веса неотрицательные.
8. **Когда лучше Флойд–Уоршелл?** Когда нужны расстояния между всеми парами на графе умеренного размера. Допускаются отрицательные рёбра.
9. **Как восстановить путь Дейкстры?** Идти по массиву предков от цели к старту, затем развернуть результат.
10. **Как восстановить путь Флойда–Уоршелла?** На каждом шаге переходить в вершину `next[текущая][цель]`. Если пара недостижима или затронута отрицательным циклом, конечного восстанавливаемого пути нет.
11. **Что такое релаксация?** Проверка, можно ли уменьшить текущее расстояние, воспользовавшись ребром или промежуточной вершиной.
12. **Как ускорить Дейкстру на разреженном графе?** Хранить списки смежности и выбирать вершину с помощью минимальной приоритетной очереди.
13. **Память Флойда–Уоршелла.** `O(V²)`. Таблица следующих вершин имеет тот же размер.
14. **Когда алгоритм становится непрактичным?** Порог зависит от времени и доступной памяти. Например, при 10 000 вершинах порядок вычислений составляет `10¹²`, а одна матрица `long long` занимает около 800 МБ.
15. **Как найти вторую кратчайшую длину?** Для маршрутов можно вести две наименьшие различные метки каждой вершины и обрабатывать их очередью. Если требуются именно простые пути без повторов, ограничение нужно учитывать отдельно.

## Вывод

На графе из 20 вершин совпали все расстояния из выбранного старта. В отдельных примерах восстановились пути и определились недостижимая вершина и отрицательный цикл.

## Репозиторий

[Алгоритмы и структуры данных](https://github.com/magatem1984-glitch/algorithms-and-data-structures-2-course-)
