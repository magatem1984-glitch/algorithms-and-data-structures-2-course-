#include "Containers.h"

#include <iostream>
#include <string>
#include <vector>

std::string toBinary(long long number) {
  if (number == 0) {
    return "0";
  }

  // Беззнаковое вычитание позволяет обработать и минимальный long long.
  auto magnitude = static_cast<unsigned long long>(number);
  if (number < 0) {
    magnitude = 0ULL - magnitude;
  }

  Stack<char> digits;
  while (magnitude > 0) {
    digits.push(magnitude % 2 == 0 ? '0' : '1');
    magnitude /= 2;
  }

  std::string result = number < 0 ? "-" : "";
  while (!digits.isEmpty()) {
    result += digits.pop();
  }
  return result;
}

void heapSort(std::vector<int>& values) {
  PriorityQueue queue;
  for (int value : values) {
    queue.push(value);
  }
  // Максимумы ставим с конца, чтобы получить порядок по возрастанию.
  for (std::size_t i = values.size(); i > 0; --i) {
    values[i - 1] = queue.pop();
  }
}

int main() {
  std::cout << "1. Перевод в двоичную систему\n";
  for (long long number : {0, 42, -13}) {
    std::cout << number << " -> " << toBinary(number) << '\n';
  }
  try {
    Stack<int> empty;
    empty.pop();
  } catch (const std::underflow_error& error) {
    std::cout << "Ошибка: " << error.what() << '\n';
  }

  std::cout << "\n2. Максимум очереди\n";
  Queue queue;
  for (int value : {9, 3, 9, 4}) {
    queue.enqueue(value);
  }
  std::cout << "Первый элемент: " << queue.front()
            << "\nМаксимум: " << queue.getMax() << '\n';
  std::cout << "Удалён: " << queue.dequeue()
            << ", максимум: " << queue.getMax() << '\n';
  queue.dequeue();
  std::cout << "Удалён: " << queue.dequeue()
            << ", максимум: " << queue.getMax() << '\n';
  queue.dequeue();
  try {
    queue.dequeue();
  } catch (const std::underflow_error& error) {
    std::cout << "Ошибка: " << error.what() << '\n';
  }

  std::cout << "\n3. Максимум дека\n";
  Deque deque;
  deque.push_back(4);
  deque.push_front(7);
  deque.push_back(7);
  deque.push_back(-2);
  std::cout << "Максимум: " << deque.getMax() << '\n';
  std::cout << "Слева удалён: " << deque.pop_front()
            << ", максимум: " << deque.getMax() << '\n';
  std::cout << "Справа удалён: " << deque.pop_back() << '\n';
  std::cout << "Справа удалён: " << deque.pop_back()
            << ", максимум: " << deque.getMax() << '\n';
  std::cout << "Остался: " << deque.pop_front() << '\n';
  try {
    deque.pop_back();
  } catch (const std::underflow_error& error) {
    std::cout << "Ошибка: " << error.what() << '\n';
  }

  std::cout << "\n4. Сортировка через приоритетную очередь\n";
  std::vector<int> values{8, -3, 5, 5, 0, 2};
  heapSort(values);
  std::cout << "Отсортированный массив:";
  for (int value : values) {
    std::cout << ' ' << value;
  }
  std::cout << '\n';
}
