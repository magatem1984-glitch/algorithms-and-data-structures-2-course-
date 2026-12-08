#include "containers.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <stack>
#include <string>
#include <vector>

template <typename Work>
double measure(Work work) {
  std::array<double, 5> times{};
  std::int64_t checksum = 0;
  for (double& time : times) {
    const auto start = std::chrono::steady_clock::now();
    checksum += work();
    const auto stop = std::chrono::steady_clock::now();
    time = std::chrono::duration<double, std::micro>(stop - start).count();
  }
  // Значение выводится за пределами замера, чтобы результат использовался.
  std::cout << checksum << ',';
  std::sort(times.begin(), times.end());
  return times[times.size() / 2];
}

std::int64_t runCustomStack(int n) {
  Stack<int> stack;
  for (int i = 0; i < n; ++i) {
    stack.push(i);
  }
  std::int64_t sum = 0;
  while (!stack.isEmpty()) {
    sum += stack.pop();
  }
  return sum;
}

std::int64_t runStlStack(int n) {
  std::stack<int> stack;
  for (int i = 0; i < n; ++i) {
    stack.push(i);
  }
  std::int64_t sum = 0;
  while (!stack.empty()) {
    sum += stack.top();
    stack.pop();
  }
  return sum;
}

int main() {
  std::cout << "Модуль -7: " << lab::abs(-7) << '\n';
  std::cout << "Модуль -2.5: " << lab::abs(-2.5) << '\n';

  Stack<std::string> words;
  words.push("первый");
  words.push("второй");
  std::cout << "Вершина строкового стека: " << words.top() << '\n';
  std::cout << "Размер стека: " << words.size() << '\n';
  std::cout << "Сняты элементы: " << words.pop() << ", " << words.pop() << '\n';
  try {
    words.pop();
  } catch (const std::out_of_range& error) {
    std::cout << "Проверка пустого стека: " << error.what() << '\n';
  }

  std::mt19937 generator(42);
  std::cout << std::fixed << std::setprecision(2);
  std::cout << "\nПоиск: 2000 запросов, медиана 5 запусков, мкс\n";
  std::cout << "Размер,Контроль 1,Контроль 2,Линейный,Бинарный\n";
  for (int n : {128, 2048, 16384}) {
    ArrayWrapper<int> array(n);
    for (int i = 0; i < n; ++i) {
      array.set(i, 2 * i);
    }

    std::uniform_int_distribution<int> distribution(0, 2 * n - 1);
    std::vector<int> queries(2000);
    for (int& query : queries) {
      query = distribution(generator);
    }

    std::cout << n << ',';
    double linear = measure([&] {
      int found = 0;
      for (int query : queries) {
        found += linearSearch(array, query);
      }
      return found;
    });
    double binary = measure([&] {
      int found = 0;
      for (int query : queries) {
        found += binarySearch(array, query);
      }
      return found;
    });
    std::cout << linear << ',' << binary << '\n';
  }

  std::cout << "\nСтек: n добавлений и n снятий, медиана 5 запусков, мкс\n";
  std::cout << "Размер,Контроль 1,Контроль 2,Stack,Стек STL\n";
  for (int n : {1000, 10000, 100000}) {
    std::cout << n << ',';
    double custom = measure([n] {
      return runCustomStack(n);
    });
    double standard = measure([n] {
      return runStlStack(n);
    });
    std::cout << custom << ',' << standard << '\n';
  }
}
