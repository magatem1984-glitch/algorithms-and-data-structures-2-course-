#include "LinkedList.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>

template <typename List>
double measureIndex(int n) {
  List list;
  for (int i = 0; i < n; ++i) {
    list.push_back(i);
  }

  std::array<double, 5> times{};
  for (double& time : times) {
    std::int64_t sum = 0;
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < n; ++i) {
      sum += list[i];
    }
    const auto stop = std::chrono::steady_clock::now();
    time = std::chrono::duration<double, std::micro>(stop - start).count();

    if (sum != 1LL * n * (n - 1) / 2) {
      throw std::logic_error("Неверная сумма элементов");
    }
  }
  std::sort(times.begin(), times.end());
  return times[times.size() / 2];
}

template <typename List>
double measurePopBack(int n) {
  std::array<double, 5> times{};
  for (double& time : times) {
    List list;
    for (int i = 0; i < n; ++i) {
      list.push_back(i);
    }

    // Заполнение списка остаётся за пределами замера.
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < n; ++i) {
      list.pop_back();
    }
    const auto stop = std::chrono::steady_clock::now();
    time = std::chrono::duration<double, std::micro>(stop - start).count();

    if (!list.empty()) {
      throw std::logic_error("После удаления список должен быть пуст");
    }
  }

  std::sort(times.begin(), times.end());
  return times[times.size() / 2];
}

int main() {
  SinglyLinkedList<int> single;
  single.push_front(2);
  single.push_front(5);
  single.push_back(3);

  std::cout << "Односвязный список: ";
  single.print(std::cout);
  std::cout << "\nМаксимум: " << single.max()
            << "\nЭлемент с индексом 2: " << single[2] << '\n';
  single[1] = 8;
  single.insert_after(single.find(8), 4);
  single.pop_back();
  single.pop_front();
  single.remove(4);
  std::cout << "После изменения и удалений: ";
  single.print(std::cout);
  std::cout << '\n';
  single.clear();

  DoublyLinkedList<std::string> both;
  both.push_front("один");
  both.push_back("два");
  both.push_back("один");
  both.insert_after(both.find("два"), "три");
  both.removeDuplicates();
  std::cout << "Двусвязный без дубликатов: ";
  both.print(std::cout);
  std::cout << "\nОбратный обход: ";
  both.printReverse(std::cout);

  const auto& view = both;
  std::cout << "\nПоследний по индексу: " << view[view.size() - 1]
            << "\nПрямой обход:";
  for (const auto& value : view) {
    std::cout << ' ' << value;
  }
  std::cout << '\n';

  both.erase(both.find("два"));
  std::cout << "После удаления из середины: ";
  both.print(std::cout);
  std::cout << '\n';

  try {
    std::cout << view[view.size()] << '\n';
  } catch (const std::out_of_range& error) {
    std::cout << "Ошибка: " << error.what() << '\n';
  }

  std::cout << std::fixed << std::setprecision(2);
  std::cout << "\nЧтение всех элементов по индексам, медиана 5 замеров, мкс\n";
  std::cout << "Размер | Односвязный | Двусвязный\n";
  for (int n : {1000, 3000, 6000}) {
    const double single_time = measureIndex<SinglyLinkedList<int>>(n);
    const double double_time = measureIndex<DoublyLinkedList<int>>(n);
    std::cout << n << " | " << single_time << " | " << double_time << '\n';
  }

  std::cout << "\nУдаление всех элементов с конца, медиана 5 замеров, мкс\n";
  std::cout << "Размер | Односвязный | Двусвязный\n";
  for (int n : {1000, 3000, 6000}) {
    const double single_time = measurePopBack<SinglyLinkedList<int>>(n);
    const double double_time = measurePopBack<DoublyLinkedList<int>>(n);
    std::cout << n << " | " << single_time << " | " << double_time << '\n';
  }
}
