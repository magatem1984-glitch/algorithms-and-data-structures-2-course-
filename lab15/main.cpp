#include <algorithm>
#include <cstddef>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

using Indices = std::vector<std::size_t>;

Indices PrefixFunction(const std::string& pattern) {
  Indices prefix(pattern.size(), 0);
  for (std::size_t i = 1; i < pattern.size(); ++i) {
    std::size_t j = prefix[i - 1];
    while (j > 0 && pattern[i] != pattern[j]) {
      j = prefix[j - 1];
    }
    if (pattern[i] == pattern[j]) {
      ++j;
    }
    prefix[i] = j;
  }
  return prefix;
}

Indices FindOccurrences(const std::string& text, const std::string& pattern,
                        const Indices& prefix) {
  Indices positions;
  if (pattern.empty()) {
    positions.resize(text.size() + 1);
    std::iota(positions.begin(), positions.end(), std::size_t{0});
    return positions;
  }

  std::size_t matched = 0;
  for (std::size_t i = 0; i < text.size(); ++i) {
    while (matched > 0 && text[i] != pattern[matched]) {
      matched = prefix[matched - 1];
    }
    if (text[i] == pattern[matched]) {
      ++matched;
    }
    if (matched == pattern.size()) {
      positions.push_back(i + 1 - pattern.size());
      // Хвост найденного совпадения может быть началом следующего.
      matched = prefix[matched - 1];
    }
  }
  return positions;
}

bool AreAnagrams(std::string first, std::string second) {
  if (first.size() != second.size()) {
    return false;
  }
  std::sort(first.begin(), first.end());
  std::sort(second.begin(), second.end());
  return first == second;
}

void PrintIndices(const Indices& indices) {
  if (indices.empty()) {
    std::cout << "нет";
  }
  for (std::size_t i = 0; i < indices.size(); ++i) {
    if (i != 0) {
      std::cout << ' ';
    }
    std::cout << indices[i];
  }
  std::cout << '\n';
}

int main() {
  std::string text;
  std::string pattern;
  std::cout << "Введите текст и образец на двух строках:\n";
  if (!std::getline(std::cin, text) || !std::getline(std::cin, pattern)) {
    std::cerr << "Ошибка: ожидались текст и образец\n";
    return 1;
  }
  const Indices prefix = PrefixFunction(pattern);
  std::cout << "Префикс-функция: ";
  PrintIndices(prefix);
  std::cout << "Позиции вхождений (с 0): ";
  PrintIndices(FindOccurrences(text, pattern, prefix));

  std::string first;
  std::string second;
  std::cout << "Введите две строки для проверки на анаграмму:\n";
  if (!std::getline(std::cin, first) || !std::getline(std::cin, second)) {
    std::cerr << "Ошибка: ожидались две строки\n";
    return 1;
  }
  std::cout << "Анаграмма: " << (AreAnagrams(first, second) ? "да" : "нет")
            << '\n';
}
