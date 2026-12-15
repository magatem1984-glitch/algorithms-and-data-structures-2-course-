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
