#include <algorithm>
#include <cstddef>
#include <iostream>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <vector>

struct Item {
  int weight;
  int value;
};

using ValueTable = std::vector<std::vector<long long>>;
using LengthTable = std::vector<std::vector<std::size_t>>;
using Sequences = std::set<std::string>;
using Memo = std::vector<std::vector<std::optional<Sequences>>>;

ValueTable SolveKnapsack(const std::vector<Item>& items, int capacity) {
  const auto width = static_cast<std::size_t>(capacity) + 1;
  ValueTable table(items.size() + 1, std::vector<long long>(width, 0));
  for (std::size_t i = 1; i <= items.size(); ++i) {
    const Item item = items[i - 1];
    const auto weight = static_cast<std::size_t>(item.weight);
    for (std::size_t w = 0; w < width; ++w) {
      table[i][w] = table[i - 1][w];
      if (weight <= w) {
        // Читаем предыдущую строку, поэтому каждый предмет берётся один раз.
        table[i][w] = std::max(table[i][w],
                               table[i - 1][w - weight] + item.value);
      }
    }
  }
  return table;
}

std::vector<std::size_t> RestoreItems(const std::vector<Item>& items,
                                      const ValueTable& table, int capacity) {
  std::vector<std::size_t> chosen;
  for (std::size_t i = items.size(); i > 0; --i) {
    if (table[i][capacity] != table[i - 1][capacity]) {
      chosen.push_back(i - 1);
      capacity -= items[i - 1].weight;
    }
  }
  std::reverse(chosen.begin(), chosen.end());
  return chosen;
}

LengthTable BuildLcsTable(const std::string& x, const std::string& y) {
  LengthTable table(x.size() + 1, std::vector<std::size_t>(y.size() + 1, 0));
  for (std::size_t i = 1; i <= x.size(); ++i) {
    for (std::size_t j = 1; j <= y.size(); ++j) {
      if (x[i - 1] == y[j - 1]) {
        table[i][j] = table[i - 1][j - 1] + 1;
      } else {
        table[i][j] = std::max(table[i - 1][j], table[i][j - 1]);
      }
    }
  }
  return table;
}

const Sequences& RestoreAll(const std::string& x, const std::string& y,
                            const LengthTable& table, std::size_t i,
                            std::size_t j, Memo& memo) {
  auto& cell = memo[i][j];
  if (cell.has_value()) {
    return *cell;
  }
  auto& sequences = cell.emplace();
  if (table[i][j] == 0) {
    sequences.insert("");
  } else if (x[i - 1] == y[j - 1]) {
    const auto& prefixes = RestoreAll(x, y, table, i - 1, j - 1, memo);
    for (const auto& prefix : prefixes) {
      sequences.insert(prefix + x[i - 1]);
    }
  } else {
    // При равенстве длин нужны оба перехода. Множество удаляет дубликаты.
    if (table[i - 1][j] == table[i][j]) {
      const auto& up = RestoreAll(x, y, table, i - 1, j, memo);
      sequences.insert(up.begin(), up.end());
    }
    if (table[i][j - 1] == table[i][j]) {
      const auto& left = RestoreAll(x, y, table, i, j - 1, memo);
      sequences.insert(left.begin(), left.end());
    }
  }
  return sequences;
}

template <typename Table>
void PrintTable(const Table& table) {
  for (const auto& row : table) {
    for (const auto value : row) {
      std::cout << value << ' ';
    }
    std::cout << '\n';
  }
}

int main() {
  int count;
  int capacity;
  std::cout << "Введите число предметов и вместимость:\n";
  if (!(std::cin >> count >> capacity) || count < 0 || capacity < 0) {
    std::cerr << "Ошибка: неверное число предметов или вместимость\n";
    return 1;
  }
  std::vector<Item> items(count);
  std::cout << "Введите вес и ценность каждого предмета:\n";
  for (auto& item : items) {
    if (!(std::cin >> item.weight >> item.value) || item.weight < 0) {
      std::cerr << "Ошибка: неверный вес или ценность\n";
      return 1;
    }
  }
  const ValueTable knapsack = SolveKnapsack(items, capacity);
  const auto selected = RestoreItems(items, knapsack, capacity);
  std::cout << "Максимальная ценность: " << knapsack.back()[capacity]
            << "\nВыбранные предметы (с 0):";
  for (const auto i : selected) {
    std::cout << ' ' << i;
  }
  if (selected.empty()) {
    std::cout << " нет";
  }
  std::cout << "\nТаблица ДП для рюкзака:\n";
  PrintTable(knapsack);

  std::string x;
  std::string y;
  std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
  std::cout << "Введите две строки, каждую с новой строки:\n";
  if (!std::getline(std::cin, x) || !std::getline(std::cin, y)) {
    std::cerr << "Ошибка: ожидались две строки\n";
    return 1;
  }
  const auto lcs = BuildLcsTable(x, y);
  Memo memo(x.size() + 1, std::vector<std::optional<Sequences>>(y.size() + 1));
  const auto& answers = RestoreAll(x, y, lcs, x.size(), y.size(), memo);
  std::cout << "Длина LCS: " << lcs.back().back() << "\nВсе различные LCS:\n";
  for (const auto& answer : answers) {
    std::cout << '"' << answer << '"' << '\n';
  }
  std::cout << "Таблица ДП для LCS:\n";
  PrintTable(lcs);
}
