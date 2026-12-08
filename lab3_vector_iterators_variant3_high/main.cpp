#include "Vector.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

int main() {
  Vector<int> numbers(3, 2);
  numbers[1] = 4;
  numbers.push_back(8);

  std::cout << "Вектор: ";
  numbers.print(std::cout);
  std::cout << "\nРазмер: " << numbers.size()
            << ", ёмкость: " << numbers.capacity()
            << "\nСумма: " << numbers.sum()
            << "\nСреднее: " << numbers.average() << '\n';

  std::cout << "Прямой обход:";
  for (int value : numbers) {
    std::cout << ' ' << value;
  }
  std::cout << '\n';

  const Vector<int>& view = numbers;
  std::cout << "Обратный обход:";
  for (auto it = view.rbegin(); it != view.rend(); ++it) {
    std::cout << ' ' << *it;
  }
  std::cout << '\n';

  Vector<int> copy(numbers);
  *copy.rbegin() = 10;
  std::sort(copy.rbegin(), copy.rend());
  std::cout << "Копия после сортировки по убыванию: ";
  copy.print(std::cout);
  std::cout << "\nОригинал: ";
  numbers.print(std::cout);
  std::cout << '\n';

  Vector<int> assigned;
  assigned = numbers;
  const auto& alias = assigned;
  assigned = alias;
  Vector<int> moved(std::move(copy));
  assigned = std::move(moved);
  std::cout << "После перемещения: ";
  assigned.print(std::cout);
  std::cout << "\nРазмеры источников после перемещения: "
            << copy.size() << ' ' << moved.size() << '\n';

  Vector<std::string> words;
  words.push_back("первый");
  words.push_back("второй");
  std::cout << "Строковый вектор: ";
  words.print(std::cout);
  std::cout << '\n';

  try {
    std::cout << view[view.size()] << '\n';
  } catch (const std::out_of_range& error) {
    std::cout << "Ошибка: " << error.what() << '\n';
  }
  try {
    std::cout << moved.average() << '\n';
  } catch (const std::domain_error& error) {
    std::cout << "Ошибка: " << error.what() << '\n';
  }
}
