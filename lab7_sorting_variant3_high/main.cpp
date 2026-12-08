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
