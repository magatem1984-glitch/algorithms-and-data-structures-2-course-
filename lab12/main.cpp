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
