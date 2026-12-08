#include <algorithm>
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

unsigned long long Factorial(unsigned n) {
  if (n > 20) {
    throw std::out_of_range("Для факториала допустимы числа от 0 до 20");
  }
  if (n <= 1) {
    return 1;
  }
  return n * Factorial(n - 1);
}

unsigned long long FibonacciStep(unsigned n, unsigned long long previous,
                                 unsigned long long current) {
  if (n == 1) {
    return current;
  }
  return FibonacciStep(n - 1, current, previous + current);
}

unsigned long long Fibonacci(unsigned n) {
  if (n > 93) {
    throw std::out_of_range("Для Фибоначчи допустимы индексы от 0 до 93");
  }
  return n == 0 ? 0 : FibonacciStep(n, 0, 1);
}

void ReverseString(std::string& text, std::size_t left, std::size_t right) {
  if (right - left <= 1) {
    return;
  }
  std::swap(text[left], text[right - 1]);
  ReverseString(text, left + 1, right - 1);
}

bool IsPalindrome(const std::string& text, std::size_t left,
                  std::size_t right) {
  if (right - left <= 1) {
    return true;
  }
  return text[left] == text[right - 1] &&
         IsPalindrome(text, left + 1, right - 1);
}

void BubbleSort(std::vector<int>& a) {
  for (std::size_t end = a.size(); end > 1; --end) {
    bool swapped = false;
    for (std::size_t j = 1; j < end; ++j) {
      if (a[j - 1] > a[j]) {
        std::swap(a[j - 1], a[j]);
        swapped = true;
      }
    }
    if (!swapped) {
      break;
    }
  }
}

void InsertionSort(std::vector<int>& a) {
  for (std::size_t i = 1; i < a.size(); ++i) {
    int value = a[i];
    std::size_t j = i;
    while (j > 0 && a[j - 1] > value) {
      a[j] = a[j - 1];
      --j;
    }
    a[j] = value;
  }
}

void SelectionSort(std::vector<int>& a) {
  for (std::size_t i = 0; i + 1 < a.size(); ++i) {
    std::size_t minimum = i;
    for (std::size_t j = i + 1; j < a.size(); ++j) {
      if (a[j] < a[minimum]) {
        minimum = j;
      }
    }
    if (i != minimum) {
      std::swap(a[i], a[minimum]);
    }
  }
}

using Sort = void (*)(std::vector<int>&);

double Measure(Sort sort, const std::vector<int>& input,
               const std::vector<int>& expected) {
  std::array<double, 5> times{};
  for (double& time : times) {
    auto values = input;
    const auto start = std::chrono::steady_clock::now();
    sort(values);
    const auto stop = std::chrono::steady_clock::now();
    if (values != expected) {
      throw std::logic_error("Ошибка сортировки");
    }
    time = std::chrono::duration<double, std::micro>(stop - start).count();
  }
  std::sort(times.begin(), times.end());
  return times[times.size() / 2];
}

int main() {
  std::cout << "Факториал 6: " << Factorial(6) << '\n';
  std::cout << "Число Фибоначчи F(10): " << Fibonacci(10) << '\n';
  std::string text = "algorithm";
  ReverseString(text, 0, text.size());
  std::cout << "Строка после разворота: " << text << '\n';
  for (const std::string word : {"level", "vector"}) {
    std::cout << word << " — палиндром: "
              << (IsPalindrome(word, 0, word.size()) ? "да" : "нет") << '\n';
  }

  std::cout << "\nОбратный порядок, медиана пяти замеров, мкс\n";
  std::cout << "n | Пузырьковая | Вставками | Выбором\n";
  std::cout << std::fixed << std::setprecision(2);
  for (int n : {500, 1500, 4500}) {
    std::vector<int> expected(n);
    std::iota(expected.begin(), expected.end(), 1);
    std::vector<int> input(expected.rbegin(), expected.rend());
    std::cout << n << " | " << Measure(BubbleSort, input, expected)
              << " | " << Measure(InsertionSort, input, expected)
              << " | " << Measure(SelectionSort, input, expected) << '\n';
  }
  return 0;
}
