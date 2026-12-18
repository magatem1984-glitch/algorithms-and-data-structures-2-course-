# Лабораторная работа № 7

## Быстрая сортировка, сортировка слиянием, пирамидальная сортировка

**Вуз** — Северо-Кавказский федеральный университет  
**Направление** — Программная инженерия, 2 курс  
**Учебный год** — 2026/2027  
**Выполнил** — Темирханов Магомед Закриевич  
**Группа** — ПИЖ-б-о-25-1  
**Вариант** — 3, продвинутый уровень  
**Язык программирования** — C++17

## 1. Цель работы

Реализовать три эффективные сортировки, распараллелить быструю сортировку через OpenMP и сравнить время работы.

## 2. Постановка задачи

Реализовать быструю сортировку, сортировку слиянием и пирамидальную сортировку. Для варианта 3 продвинутого уровня добавить параллельную быструю сортировку на OpenMP. Пирамидальную сортировку проверить на случайных массивах размера 100, 1000 и 10 000. Добавить min-heap для убывающего порядка, как в варианте 3 среднего уровня.

## 3. Теоретическая часть и идея решения

Быстрая сортировка разделяет значения относительно опорного. Сортировка слиянием делит массив пополам и сливает отсортированные части. Пирамидальная сортировка сначала строит кучу, затем последовательно перемещает её корень в конец активного диапазона.

## 4. Листинг программы

### `main.cpp`

```cpp
#include <omp.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <functional>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

int MedianOfThree(int x, int y, int z) {
  return std::clamp(y, std::min(x, z), std::max(x, z));
}

void QuickSortRange(int* a, int left, int right, int task_depth) {
  constexpr int kTaskThreshold = 4096;
  while (right - left >= 2) {
    const int middle = left + (right - left) / 2;
    const int pivot = MedianOfThree(a[left], a[middle], a[right - 1]);
    int lows = left;
    int i = left;
    int highs = right;
    // После разбиения: меньше опоры, равны опоре, больше опоры.
    while (i < highs) {
      if (a[i] < pivot) {
        std::swap(a[lows], a[i]);
        ++lows;
        ++i;
      } else if (a[i] > pivot) {
        --highs;
        std::swap(a[i], a[highs]);
      } else {
        ++i;
      }
    }

    if (task_depth > 0 && right - left >= kTaskThreshold &&
        lows - left >= 2 && right - highs >= 2) {
      const int next_depth = task_depth - 1;
#pragma omp task firstprivate(a, left, lows, next_depth)
      {
        QuickSortRange(a, left, lows, next_depth);
      }
      QuickSortRange(a, highs, right, next_depth);
#pragma omp taskwait
      return;
    }

    // В рекурсию отправляем меньшую часть, большую продолжаем в цикле.
    if (lows - left < right - highs) {
      QuickSortRange(a, left, lows, 0);
      left = highs;
    } else {
      QuickSortRange(a, highs, right, 0);
      right = lows;
    }
  }
}

void QuickSort(std::vector<int>& a) {
  QuickSortRange(a.data(), 0, static_cast<int>(a.size()), 0);
}

void ParallelQuickSort(std::vector<int>& a) {
  constexpr int kMaxTaskDepth = 4;
#pragma omp parallel
  {
#pragma omp single
    {
      QuickSortRange(a.data(), 0, static_cast<int>(a.size()), kMaxTaskDepth);
    }
  }
}

void MergeSortRange(std::vector<int>& a, std::vector<int>& buffer,
                    int left, int right) {
  if (right - left < 2) {
    return;
  }
  const int mid = left + (right - left) / 2;
  MergeSortRange(a, buffer, left, mid);
  MergeSortRange(a, buffer, mid, right);
  int i = left;
  int j = mid;
  int k = left;
  while (i < mid && j < right) {
    // При равенстве берём элемент левой половины, сохраняя порядок.
    buffer[k++] = a[i] <= a[j] ? a[i++] : a[j++];
  }
  while (i < mid) {
    buffer[k++] = a[i++];
  }
  while (j < right) {
    buffer[k++] = a[j++];
  }
  std::copy(buffer.begin() + left, buffer.begin() + right, a.begin() + left);
}

void MergeSort(std::vector<int>& a) {
  std::vector<int> buffer(a.size());
  MergeSortRange(a, buffer, 0, static_cast<int>(a.size()));
}

template <typename Better>
void SiftDown(std::vector<int>& a, int root, int end, Better better) {
  while (root < end / 2) {
    int child = 2 * root + 1;
    if (child + 1 < end && better(a[child + 1], a[child])) {
      ++child;
    }
    if (!better(a[child], a[root])) {
      break;
    }
    std::swap(a[root], a[child]);
    root = child;
  }
}

template <typename Better>
void HeapSort(std::vector<int>& a, Better better) {
  const int n = static_cast<int>(a.size());
  for (int i = n / 2; i > 0; --i) {
    SiftDown(a, i - 1, n, better);
  }
  for (int end = n; end > 1; --end) {
    std::swap(a[0], a[end - 1]);
    SiftDown(a, 0, end - 1, better);
  }
}

template <typename Sort>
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
  omp_set_dynamic(0);
  omp_set_num_threads(std::min(4, omp_get_max_threads()));
  std::cout << "Потоков OpenMP: до " << omp_get_max_threads() << '\n';

  std::vector<int> sample{5, -2, 5, 0, 3};
  HeapSort(sample, std::less<int>{});
  std::cout << "Сортировка min-heap по убыванию:";
  for (int value : sample) {
    std::cout << ' ' << value;
  }
  std::cout << "\n\nСлучайные данные, медиана пяти замеров, мкс\n";
  std::cout << "n | Быстрая | OpenMP | Слиянием | Max-heap | Min-heap\n";

  std::mt19937 generator(42);
  std::uniform_int_distribution<int> distribution(-10000, 10000);
  std::cout << std::fixed << std::setprecision(2);
  for (int n : {100, 1000, 10000, 200000}) {
    std::vector<int> input(n);
    for (int& value : input) {
      value = distribution(generator);
    }
    auto expected = input;
    std::sort(expected.begin(), expected.end());
    const std::vector<int> descending(expected.rbegin(), expected.rend());
    const double quick = Measure(QuickSort, input, expected);
    const double parallel = Measure(ParallelQuickSort, input, expected);
    const double merge = Measure(MergeSort, input, expected);
    const double max_heap = Measure(
        [](auto& a) { HeapSort(a, std::greater<int>{}); }, input, expected);
    const double min_heap = Measure(
        [](auto& a) { HeapSort(a, std::less<int>{}); }, input, descending);
    std::cout << n << " | " << quick << " | " << parallel << " | " << merge
              << " | " << max_heap << " | " << min_heap << '\n';
  }
  return 0;
}
```

## 5. Результаты работы

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -fopenmp main.cpp -o lab7
./lab7
```

![Сборка и запуск программы](result.png)

На примере с отрицательным числом и повтором min-heap дал `5 5 3 0 -2`. Все результаты сверены со `std::sort`. Для каждого размера использовались одинаковые случайные данные. Медиана пяти запусков приведена в микросекундах, без копирования исходного массива. Параллельная версия измеряется с затратами на запуск команды OpenMP.

| n | Быстрая | OpenMP | Слиянием | Max-heap | Min-heap |
| --- | --- | --- | --- | --- | --- |
| 100 | 1.39 | 4.50 | 1.28 | 1.50 | 1.50 |
| 1000 | 13.53 | 24.26 | 26.12 | 27.43 | 29.20 |
| 10000 | 551.59 | 223.56 | 571.60 | 616.87 | 640.16 |
| 200000 | 11222.50 | 4039.68 | 15586.43 | 18590.24 | 17506.36 |

На самом большом массиве OpenMP оказался быстрее последовательного Quick Sort. На малых массивах накладные расходы могут оказаться больше выигрыша. По одному эксперименту нельзя гарантировать ускорение на другой машине.

Дополнительно проверены пустой массив, один элемент, все равные, возрастающий и убывающий порядок, а также размеры около порога запуска задач OpenMP.

## 6. Анализ сложности

| Алгоритм | Время | Дополнительная память | Устойчивость |
|---|---|---|---|
| Быстрая сортировка | Обычно Θ(n log n), худший случай Θ(n²); одинаковые ключи Θ(n) в этой реализации | O(log n) стек даже при плохих разбиениях, поскольку рекурсивно обрабатывается меньший кусок | Нет |
| Параллельная быстрая | Тот же порядок суммарной работы. Разбиение каждого диапазона выполняется последовательно | O(log n) стек на поток, число уровней задач ограничено | Нет |
| Сортировка слиянием | Θ(n log n) | Θ(n) | Да |
| Пирамидальная | O(n log n), худший случай Θ(n log n) | O(1) | Нет |

Построение кучи занимает Θ(n), одно просеивание — O(log n). При близких к равным разбиениях по уровням Quick Sort проходит O(n) элементов, уровней O(log n). Медиана трёх снижает риск плохого выбора, сохраняя квадратичный худший случай.

## 7. Ответы на контрольные вопросы

1. У классического Quick Sort лучшее и среднее время Θ(n log n), худшее Θ(n²). В трёхчастной версии массив одинаковых значений обрабатывается за Θ(n).
2. Худший случай возникает, когда опорный элемент снова и снова оставляет почти весь диапазон по одну сторону.
3. Можно выбирать случайную опору или медиану трёх, выделять равные ключи в отдельную часть и переключаться на Heap Sort при слишком глубокой рекурсии.
4. Merge Sort работает за Θ(n log n). На каждом уровне сливаются все n элементов, а разбиение пополам даёт Θ(log n) уровней.
5. Merge Sort даёт предсказуемое время и устойчивость. Для массива ему обычно нужен буфер O(n), а это добавляет копирование.
6. Построить кучу, перенести корень в конец активного диапазона и просеять новый корень. Построение Θ(n), весь алгоритм O(n log n).
7. Merge Sort устойчив, если при равенстве первым брать элемент левой половины.
8. Merge Sort хранит буфер O(n). У Quick Sort есть стек рекурсии. Итеративный Heap Sort использует O(1) дополнительной памяти.
9. Это зависит от реализации. Естественное слияние может использовать уже упорядоченные участки. Простой Quick Sort с первой опорой на таких входах может выродиться.
10. Куча позволяет быстро выбрать очередной максимум. После его удаления свойство восстанавливается за O(log n).
11. Принцип состоит в разбиении задачи на подзадачи. Quick Sort разделяет по значениям до рекурсии, Merge Sort делит по индексам и объединяет после неё.
12. Да. Можно хранить границы необработанных диапазонов в явном стеке.
13. Quick Sort работает внутри исходного массива. При удачных разбиениях он хорошо использует кэш и избегает копирования каждого уровня в буфер.
14. Heap Sort подходит, когда нужны гарантированное O(n log n) в худшем случае и постоянная дополнительная память.
15. При жёстком ограничении памяти выбрал бы итеративный Heap Sort, если устойчивость не требуется.

## 8. Что объяснить на защите

- **`QuickSortRange`.** Опору выбираю как медиану первого, среднего и последнего элементов. За один проход получаю три части, поэтому группу равных опоре можно исключить из рекурсии.
- **`ParallelQuickSort`.** Создаю одну команду OpenMP. После разбиения одна часть запускается как задача, другая обрабатывается текущим потоком. Диапазоны не пересекаются. `taskwait` ждёт дочернюю задачу. Порог 4096 и ограничение глубины сокращают расходы на задачи. Без создания задачи меньшую часть обрабатываю рекурсивно, большую — в текущем цикле.
- **`MergeSortRange`.** После рекурсии два индекса идут по половинам и выбирают меньший элемент. При равенстве выбираю левый. Один рабочий буфер используется на всех уровнях.
- **`HeapSort` и `SiftDown`.** Сначала просеиваю внутренние узлы от последнего к корню. Затем переставляю корень в конец. С max-heap получаю возрастание, с min-heap — убывание.

## 9. Вывод

Сравнил последовательную и параллельную быструю сортировку, слияние и две версии кучи. Проверил результаты по эталону и увидел, что выигрыш от распараллеливания зависит от размера входа.

[Git-репозиторий с лабораторными работами](https://github.com/magatem1984-glitch/algorithms-and-data-structures-2-course-)
