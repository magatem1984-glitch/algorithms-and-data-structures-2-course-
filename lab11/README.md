# Лабораторная работа № 11

## Представление графов. DFS и BFS

**Вуз** — Северо-Кавказский федеральный университет  
**Дисциплина** — Алгоритмы и структуры данных  
**Направление** — Программная инженерия, 2 курс  
**Учебный год** — 2026/2027  
**Выполнил** — Темирханов Магомед Закриевич  
**Группа** — ПИЖ-б-о-25-1  
**Вариант** — 3  
**Язык программирования** — C++17

## Цель работы

Реализовать ориентированный невзвешенный граф и проверить, как DFS и BFS обходят его вершины.

## Постановка задачи

Хранить граф списками смежности. Реализовать добавление и удаление дуг, рекурсивный DFS, итеративный DFS и BFS. Вывести компоненты связности и восстановить кратчайший путь для указанной пары вершин.

## Идея решения

Для каждой вершины храню список дуг, которые из неё выходят. Добавление дуги `u → v` меняет только список вершины `u`. Повтор той же дуги пропускается.

DFS идёт по соседям в глубину. Рекурсивный вариант пользуется стеком вызовов, итеративный хранит вершины и позицию следующего соседа явно. Оба обходят соседей в одном порядке. BFS кладёт вершины в очередь по мере открытия и запоминает предка каждой вершины. Чтобы восстановить путь, иду от цели по предкам к старту и разворачиваю полученный список.

У ориентированного графа можно проверить два вида связности. Для **слабых компонент** временно добавляю обратные дуги и обхожу полученный граф. Для **сильных компонент** использую два прохода Косарайю. Первый DFS записывает вершины при выходе, второй обходит граф с обратными дугами в обратном порядке выхода.

## Листинг программы

### main.cpp

```cpp
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <queue>
#include <stdexcept>
#include <vector>

using Lists = std::vector<std::vector<int>>;

class Graph {
 public:
  explicit Graph(int size) : edges_(size) {}

  const Lists& Edges() const {
    return edges_;
  }

  void AddEdge(int from, int to) {
    auto& neighbors = edges_[from];
    if (std::find(neighbors.begin(), neighbors.end(), to) == neighbors.end()) {
      neighbors.push_back(to);
    }
  }

  void RemoveEdge(int from, int to) {
    auto& neighbors = edges_[from];
    const auto it = std::find(neighbors.begin(), neighbors.end(), to);
    if (it != neighbors.end()) {
      neighbors.erase(it);
    }
  }

 private:
  Lists edges_;
};

void Dfs(const Lists& edges, int v, std::vector<bool>& visited,
         std::vector<int>& order) {
  visited[v] = true;
  order.push_back(v);
  for (int to : edges[v]) {
    if (!visited[to]) {
      Dfs(edges, to, visited, order);
    }
  }
}

std::vector<int> IterativeDfs(const Lists& edges, int start) {
  std::vector<int> order;
  std::vector<bool> visited(edges.size(), false);
  std::vector<std::size_t> next(edges.size(), 0);
  std::vector<int> stack{start};
  visited[start] = true;
  order.push_back(start);

  // Вершина остаётся в стеке, пока не перебраны все её соседи.
  while (!stack.empty()) {
    const int v = stack.back();
    if (next[v] == edges[v].size()) {
      stack.pop_back();
      continue;
    }
    const int to = edges[v][next[v]++];
    if (!visited[to]) {
      visited[to] = true;
      stack.push_back(to);
      order.push_back(to);
    }
  }
  return order;
}

struct BfsResult {
  std::vector<int> order;
  std::vector<int> parent;
};

BfsResult Bfs(const Lists& edges, int start) {
  BfsResult result{{}, std::vector<int>(edges.size(), -1)};
  std::queue<int> queue;
  result.parent[start] = start;
  queue.push(start);
  while (!queue.empty()) {
    const int v = queue.front();
    queue.pop();
    result.order.push_back(v);
    for (int to : edges[v]) {
      if (result.parent[to] == -1) {
        result.parent[to] = v;
        queue.push(to);
      }
    }
  }
  return result;
}

std::vector<int> RestorePath(const BfsResult& result, int start, int end) {
  if (result.parent[end] == -1) {
    return {};
  }
  std::vector<int> path{end};
  while (path.back() != start) {
    path.push_back(result.parent[path.back()]);
  }
  std::reverse(path.begin(), path.end());
  return path;
}

Lists WeakComponents(const Lists& edges) {
  Lists undirected = edges;
  for (std::size_t v = 0; v < edges.size(); ++v) {
    for (int to : edges[v]) {
      undirected[to].push_back(static_cast<int>(v));
    }
  }

  Lists components;
  std::vector<bool> visited(edges.size(), false);
  for (std::size_t v = 0; v < edges.size(); ++v) {
    if (!visited[v]) {
      components.emplace_back();
      Dfs(undirected, static_cast<int>(v), visited, components.back());
    }
  }
  return components;
}

void DfsFinish(const Lists& edges, int v, std::vector<bool>& visited,
               std::vector<int>& order) {
  visited[v] = true;
  for (int to : edges[v]) {
    if (!visited[to]) {
      DfsFinish(edges, to, visited, order);
    }
  }
  order.push_back(v);
}

Lists StrongComponents(const Lists& edges) {
  Lists reverse(edges.size());
  std::vector<int> order;
  std::vector<bool> visited(edges.size(), false);
  for (std::size_t v = 0; v < edges.size(); ++v) {
    if (!visited[v]) {
      DfsFinish(edges, static_cast<int>(v), visited, order);
    }
    for (int to : edges[v]) {
      reverse[to].push_back(static_cast<int>(v));
    }
  }

  // Второй проход Косарайю идёт по обратным дугам.
  Lists components;
  std::fill(visited.begin(), visited.end(), false);
  for (auto it = order.rbegin(); it != order.rend(); ++it) {
    if (!visited[*it]) {
      components.emplace_back();
      Dfs(reverse, *it, visited, components.back());
    }
  }
  return components;
}

void PrintVertices(const std::vector<int>& vertices) {
  for (std::size_t i = 0; i < vertices.size(); ++i) {
    if (i != 0) {
      std::cout << ' ';
    }
    std::cout << vertices[i];
  }
  std::cout << '\n';
}

void PrintComponents(Lists components) {
  for (auto& component : components) {
    std::sort(component.begin(), component.end());
  }
  std::sort(components.begin(), components.end());
  for (const auto& component : components) {
    PrintVertices(component);
  }
}

int ReadVertex(int size) {
  int vertex;
  if (!(std::cin >> vertex) || vertex < 0 || vertex >= size) {
    throw std::invalid_argument("Неверный номер вершины");
  }
  return vertex;
}

int main() {
  try {
    int size;
    int count;
    std::cout << "Введите число вершин и дуг:\n";
    if (!(std::cin >> size >> count) || size <= 0 || count < 0) {
      throw std::invalid_argument("Неверный размер графа");
    }
    Graph graph(size);
    std::cout << "Введите дуги (откуда куда), нумерация с 0:\n";
    for (int i = 0; i < count; ++i) {
      const int from = ReadVertex(size);
      const int to = ReadVertex(size);
      graph.AddEdge(from, to);
    }
    std::cout << "Введите начальную и конечную вершины:\n";
    const int start = ReadVertex(size);
    const int end = ReadVertex(size);

    const Lists& edges = graph.Edges();
    std::cout << "Список смежности:\n";
    for (int v = 0; v < size; ++v) {
      std::cout << v << ": ";
      PrintVertices(edges[v]);
    }

    std::vector<int> recursive;
    std::vector<bool> visited(size, false);
    Dfs(edges, start, visited, recursive);
    const BfsResult bfs = Bfs(edges, start);
    std::cout << "DFS (рекурсия): ";
    PrintVertices(recursive);
    std::cout << "DFS (стек): ";
    PrintVertices(IterativeDfs(edges, start));
    std::cout << "BFS: ";
    PrintVertices(bfs.order);

    std::cout << "Слабые компоненты связности:\n";
    PrintComponents(WeakComponents(edges));
    std::cout << "Сильные компоненты связности:\n";
    PrintComponents(StrongComponents(edges));

    const auto path = RestorePath(bfs, start, end);
    std::cout << "Кратчайший путь " << start << " -> " << end << ": ";
    if (path.empty()) {
      std::cout << "пути нет\n";
    } else {
      PrintVertices(path);
      std::cout << "Длина: " << path.size() - 1 << '\n';
    }

    for (int from = 0; from < size; ++from) {
      if (!edges[from].empty()) {
        const int to = edges[from].front();
        graph.RemoveEdge(from, to);
        std::cout << "После удаления дуги " << from << " -> " << to
                  << " список вершины " << from << ": ";
        PrintVertices(edges[from]);
        break;
      }
    }
  } catch (const std::invalid_argument& error) {
    std::cerr << "Ошибка: " << error.what() << '\n';
    return 1;
  }
}
```

## Запуск и проверка

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp -o lab11
./lab11
```

Первая строка содержит число вершин и дуг. Далее идут дуги, на последней строке — начало обхода и цель.

```text
8 9
0 1
0 2
1 3
2 3
3 1
3 4
4 2
5 6
6 5
0 4
```

![Ориентированный граф из примера](graph.svg)

Синим показан путь `0 → 1 → 3 → 4`. Вершина `7` изолирована.

```text
Введите число вершин и дуг:
Введите дуги (откуда куда), нумерация с 0:
Введите начальную и конечную вершины:
Список смежности:
0: 1 2
1: 3
2: 3
3: 1 4
4: 2
5: 6
6: 5
7:
DFS (рекурсия): 0 1 3 4 2
DFS (стек): 0 1 3 4 2
BFS: 0 1 2 3 4
Слабые компоненты связности:
0 1 2 3 4
5 6
7
Сильные компоненты связности:
0
1 2 3 4
5 6
7
Кратчайший путь 0 -> 4: 0 1 3 4
Длина: 3
После удаления дуги 0 -> 1 список вершины 0: 2
```

Если в последней строке вместо `0 4` ввести `0 7`, программа сообщает, что пути нет. При одинаковых начальной и конечной вершинах длина пути равна нулю.

## Анализ сложности

| Операция | Время | Память |
| --- | --- | --- |
| Хранение графа | — | `O(V + E)` |
| Добавление без дубликатов, проверка и удаление дуги из `u` | `O(deg⁺(u))` | `O(1)` сверх списка |
| DFS или BFS | `O(V + E)` | `O(V)` |
| Слабые или сильные компоненты | `O(V + E)` | `O(V + E)` |
| Восстановление пути из предков | `O(V)` | `O(V)` |

Компоненты и вершины внутри них сортируются только при печати. Для этого добавляется до `O(V log V)` времени. У матрицы смежности хранение стоит `O(V²)`, проверка дуги — `O(1)`, а перебор соседей — `O(V)`.

## Контрольные вопросы

1. **Что такое граф?** Множество вершин и множество рёбер между ними.
2. **Что меняет направление ребра?** Дуга `u → v` разрешает идти от `u` к `v`. Неориентированное ребро можно пройти в обе стороны.
3. **Что такое матрица смежности?** Таблица `V × V`, в которой ячейка показывает наличие ребра. Ребро проверяется сразу, но память выделяется под все пары.
4. **Что такое список смежности?** Для каждой вершины хранится список соседей. Память зависит от реального числа рёбер, а для проверки ребра список приходится просматривать.
5. **Как выбрать представление?** Матрица удобна при плотном графе или частых проверках отдельных рёбер. Список подходит для разреженного графа и обходов.
6. **Как проверить ребро?** В матрице за `O(1)`, в обычном списке за `O(deg⁺(u))` для дуги из `u`.
7. **Сколько занимает перебор соседей?** `O(V)` в матрице и `O(deg⁺(u))` в списке.
8. **Как работает DFS?** Посещает вершину, выбирает непосещённого соседа и проходит его ветвь до возврата.
9. **Для чего нужен DFS?** Для поиска компонент, циклов, топологической сортировки и проверки достижимости.
10. **Как работает BFS?** Обрабатывает вершины в порядке добавления в очередь и сначала проходит слой на меньшем расстоянии.
11. **Для чего нужен BFS?** Для поиска расстояний и путей в невзвешенном графе, проверки достижимости и двудольности.
12. **Чем отличаются две версии DFS?** Рекурсивная хранит состояние в стеке вызовов. Итеративная хранит его явно.
13. **Почему BFS находит кратчайший путь?** BFS открывает вершины по возрастанию числа рёбер от старта. DFS может сначала пройти длинную ветвь.
14. **Как найти компоненты через DFS?** В неориентированном графе запускать DFS из каждой ещё не посещённой вершины. Для сильных компонент ориентированного графа нужны два упорядоченных прохода Косарайю.
15. **Как проверить наличие цикла в DFS?** В ориентированном графе цикл обнаруживается по дуге в вершину текущей рекурсии. В простом неориентированном графе проверяют рёбра в посещённую вершину, пропуская ребро к родителю.

## Вывод

Оба DFS дали одинаковый порядок. BFS нашёл путь длины 3, а поиск компонент обнаружил отдельную группу `5, 6` и одиночную вершину `7`. По сильной связности вершина `0` выделилась в свою компоненту, так как из остальных вершин пути обратно к ней нет.

## Репозиторий

[Алгоритмы и структуры данных](https://github.com/magatem1984-glitch/algorithms-and-data-structures-2-course-)
