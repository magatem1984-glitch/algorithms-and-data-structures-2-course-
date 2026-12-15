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
