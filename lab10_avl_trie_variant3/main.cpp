#include "Trees.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

struct Times {
  double insert;
  double search;
};

template <typename Tree>
Times Measure(const std::vector<std::string>& keys,
              const std::vector<std::string>& queries) {
  using Clock = std::chrono::steady_clock;
  using Micros = std::chrono::duration<double, std::micro>;
  std::array<double, 3> insertion{};
  std::array<double, 3> search{};
  for (std::size_t trial = 0; trial < insertion.size(); ++trial) {
    Tree tree;
    const auto start = Clock::now();
    for (const auto& key : keys) {
      tree.insert(key);
    }
    const auto middle = Clock::now();
    std::size_t found = 0;
    for (const auto& key : queries) {
      found += tree.contains(key);
    }
    const auto end = Clock::now();
    if (found != keys.size()) {
      throw std::logic_error("Результат поиска неверен");
    }
    insertion[trial] = Micros(middle - start).count();
    search[trial] = Micros(end - middle).count();
  }
  std::sort(insertion.begin(), insertion.end());
  std::sort(search.begin(), search.end());
  return {insertion[1], search[1]};
}

std::string MakeKey(int number) {
  std::string word(6, 'a');
  for (auto it = word.rbegin(); it != word.rend(); ++it) {
    *it += number % 26;
    number /= 26;
  }
  return word;
}

template <typename Tree>
void SaveDiagram(const Tree& tree, const char* name) {
  std::ofstream out(name);
  tree.WriteDot(out);
  out.close();
  if (!out) {
    throw std::runtime_error("Не удалось записать схему");
  }
}

int main() {
  SearchTree<true> avl;
  for (const char* key : {"30", "10", "20", "40", "50", "35"}) {
    avl.insert(key);
  }
  std::cout << "AVL: 35 найден — " << (avl.contains("35") ? "да" : "нет")
            << ", 99 найден — " << (avl.contains("99") ? "да" : "нет") << '\n';
  avl.erase("30");
  std::cout << "После удаления 30 он найден — "
            << (avl.contains("30") ? "да" : "нет")
            << ", баланс сохранён — " << (avl.IsBalanced() ? "да" : "нет")
            << '\n';
  SaveDiagram(avl, "avl.dot");

  Trie trie;
  for (const char* word : {"car", "cart", "cat", "dog"}) {
    trie.insert(word);
  }
  std::cout << "Trie: слово ca — " << (trie.contains("ca") ? "да" : "нет")
            << ", префикс ca — " << (trie.StartsWith("ca") ? "да" : "нет")
            << "\nВсе слова с префиксом ca:";
  for (const auto& word : trie.WordsWithPrefix("ca")) {
    std::cout << ' ' << word;
  }
  trie.erase("car");
  std::cout << "\nПосле удаления car: car — "
            << (trie.contains("car") ? "найдено" : "не найдено")
            << ", cart — " << (trie.contains("cart") ? "найдено" : "не найдено")
            << '\n';
  SaveDiagram(trie, "trie.dot");

  std::mt19937 generator(42);
  std::cout << "\nМедиана трёх замеров, мкс\n";
  std::cout << "Порядок | n | BST вставка | BST поиск | AVL вставка | AVL поиск"
            << " | Trie вставка | Trie поиск\n";
  std::cout << std::fixed << std::setprecision(2);
  for (int n : {1000, 5000, 10000}) {
    std::vector<std::string> keys;
    std::vector<std::string> queries;
    for (int i = 0; i < n; ++i) {
      keys.push_back(MakeKey(2 * i));
      queries.push_back(MakeKey(2 * i));
      queries.push_back(MakeKey(2 * i + 1));
    }
    std::shuffle(queries.begin(), queries.end(), generator);
    for (bool sorted : {false, true}) {
      auto input = keys;
      if (!sorted) {
        std::shuffle(input.begin(), input.end(), generator);
      }
      const Times bst = Measure<SearchTree<false>>(input, queries);
      const Times balanced = Measure<SearchTree<true>>(input, queries);
      const Times prefix = Measure<Trie>(input, queries);
      std::cout << (sorted ? "По возрастанию" : "Случайный") << " | " << n
                << " | " << bst.insert << " | " << bst.search
                << " | " << balanced.insert << " | " << balanced.search
                << " | " << prefix.insert << " | " << prefix.search << '\n';
    }
  }
  return 0;
}
