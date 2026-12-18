# Лабораторная работа № 17

## Реализация мини-проекта. Каталог транспорта

**Вуз** — Северо-Кавказский федеральный университет  
**Дисциплина** — Алгоритмы и структуры данных  
**Направление** — Программная инженерия, 2 курс  
**Учебный год** — 2026/2027  
**Выполнил** — Темирханов Магомед Закриевич  
**Группа** — ПИЖ-б-о-25-1  
**Вариант** — 3  
**Уровень** — продвинутый  
**Язык программирования** — C++17

## Цель работы

Реализовать консольный мини-проект с полиморфным каталогом, алгоритмами STL, сериализацией и обработкой исключений.

## Постановка задачи

Продвинутый вариант 3 в таблице этой работы — транспорт. Каталог должен хранить автомобили, грузовики и мотоциклы, сортировать их по цене, году и мощности и находить записи по марке, типу и цене. Нужны добавление и удаление записей, сохранение и загрузка через меню.

В задании № 16 для продвинутого варианта 3 назначена библиотека. Здесь использованы те же принципы построения иерархии, но предметная область взята из таблицы № 17.

## Идея решения

`Vehicle` хранит общие сведения о транспорте. У автомобиля есть число мест, у грузовика — грузоподъёмность, у мотоцикла — объём двигателя. В каталоге храню `std::vector<std::unique_ptr<Vehicle>>`. Объекты печатаются через базовый указатель, а название и характеристику подставляет конкретный тип.

Для сортировки использую `std::stable_sort` с выбранным критерием. При одинаковом значении сохраняется текущий порядок. Поиск проходит по каталогу один раз. Марка сравнивается целиком с учётом регистра, тип выбирается по номеру, цена задаётся как верхняя граница.

В текстовом файле первая строка указывает формат `VEHICLES 1`. Каждая запись содержит код типа и поля транспорта. По коду фабрика восстанавливает нужный класс. Загрузка собирает новый каталог во временном векторе. Старый каталог заменяется после успешного чтения файла целиком. При сохранении новая копия сначала записывается во временное место рядом с файлом назначения.

![Диаграмма классов каталога транспорта](uml.svg)

## Листинг программы

### ConsoleFiles.h

```cpp
#ifndef LAB_CONSOLE_FILES_H_
#define LAB_CONSOLE_FILES_H_

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>

struct EndOfInput {};

inline std::string ReadLine(const char* prompt) {
  std::cout << prompt;
  std::string value;
  if (!std::getline(std::cin, value)) {
    throw EndOfInput{};
  }
  return value;
}

inline bool IsBlank(const std::string& value) {
  return value.find_first_not_of(" \t\r\n") == std::string::npos;
}

inline std::string ReadText(const char* prompt) {
  for (;;) {
    auto value = ReadLine(prompt);
    if (!IsBlank(value)) {
      return value;
    }
    std::cout << "Ошибка: введите непустую строку.\n";
  }
}

inline long long ParseNumber(const std::string& text, long long min,
                             long long max) {
  std::size_t end = 0;
  long long value;
  try {
    value = std::stoll(text, &end);
  } catch (const std::invalid_argument&) {
    throw std::invalid_argument("ожидалось целое число");
  } catch (const std::out_of_range&) {
    throw std::out_of_range("число вне допустимого диапазона");
  }
  if (text.find_first_not_of(" \t\r\n", end) != std::string::npos) {
    throw std::invalid_argument("ожидалось целое число");
  }
  if (value < min || value > max) {
    throw std::out_of_range("допустимый диапазон: " + std::to_string(min) +
                            "–" + std::to_string(max));
  }
  return value;
}

inline long long ReadNumber(const char* prompt, long long min, long long max) {
  for (;;) {
    const auto value = ReadLine(prompt);
    try {
      return ParseNumber(value, min, max);
    } catch (const std::logic_error& error) {
      std::cout << "Ошибка: " << error.what() << ". Повторите ввод.\n";
    }
  }
}

inline bool HasExtraFields(std::istringstream& record) {
  std::string extra;
  return static_cast<bool>(record >> extra);
}

inline std::ifstream OpenTextFile(const std::string& name, const char* header) {
  std::ifstream input(name);
  if (!input) {
    throw std::runtime_error("Не удалось открыть файл " + name);
  }
  std::string line;
  if (!std::getline(input, line) || line != header) {
    throw std::runtime_error("Неверный формат файла");
  }
  return input;
}

template <typename Write>
void SaveTextFile(const std::string& name, Write write) {
  namespace fs = std::filesystem;
  const fs::path target(name);
  fs::path staging = target;
  staging += ".saving";

  std::error_code error;
  if (!fs::create_directory(staging, error)) {
    throw std::runtime_error("Не удалось подготовить запись в " + name);
  }

  // Старый файл заменяется только после успешной записи новой копии.
  const fs::path temporary = staging / "data.txt";
  try {
    std::ofstream output(temporary);
    if (!output) {
      throw std::runtime_error("Не удалось открыть файл для записи");
    }
    write(output);
    output.close();
    if (!output) {
      throw std::runtime_error("Ошибка записи");
    }
    fs::rename(temporary, target, error);
    if (error) {
      throw std::runtime_error("Не удалось заменить файл " + name);
    }
  } catch (...) {
    fs::remove(temporary, error);
    fs::remove(staging, error);
    throw;
  }
  fs::remove(staging, error);
}

#endif  // LAB_CONSOLE_FILES_H_
```

### Vehicle.h

```cpp
#ifndef LAB17_VEHICLE_H_
#define LAB17_VEHICLE_H_

#include <iomanip>
#include <ostream>
#include <string>
#include <utility>

enum class VehicleKind { kCar = 1, kTruck, kMotorcycle };

struct VehicleInfo {
  std::string brand;
  std::string model;
  int year;
  long long price;
  int power;
};

class Vehicle {
 public:
  explicit Vehicle(VehicleInfo info) : info_(std::move(info)) {}

  virtual ~Vehicle() = default;
  virtual VehicleKind Kind() const = 0;
  virtual const char* Name() const = 0;
  virtual const char* DetailName() const = 0;
  virtual int Detail() const = 0;

  const VehicleInfo& Info() const {
    return info_;
  }

  void Print(std::ostream& out) const {
    out << Name() << " | " << info_.brand << ' ' << info_.model << " | "
        << info_.year << " | " << info_.price << " руб. | "
        << info_.power << " л. с. | " << DetailName() << ": " << Detail()
        << '\n';
  }

  void Save(std::ostream& out) const {
    out << static_cast<int>(Kind()) << ' ' << info_.year << ' ' << info_.price
        << ' ' << info_.power << ' ' << Detail() << ' '
        << std::quoted(info_.brand) << ' ' << std::quoted(info_.model) << '\n';
  }

 private:
  VehicleInfo info_;
};

class Car final : public Vehicle {
 public:
  Car(VehicleInfo info, int seats) : Vehicle(std::move(info)), seats_(seats) {}

  VehicleKind Kind() const override {
    return VehicleKind::kCar;
  }

  const char* Name() const override {
    return "Автомобиль";
  }

  const char* DetailName() const override {
    return "мест";
  }

  int Detail() const override {
    return seats_;
  }

 private:
  int seats_;
};

class Truck final : public Vehicle {
 public:
  Truck(VehicleInfo info, int capacity)
      : Vehicle(std::move(info)), capacity_(capacity) {}

  VehicleKind Kind() const override {
    return VehicleKind::kTruck;
  }

  const char* Name() const override {
    return "Грузовик";
  }

  const char* DetailName() const override {
    return "грузоподъёмность, кг";
  }

  int Detail() const override {
    return capacity_;
  }

 private:
  int capacity_;
};

class Motorcycle final : public Vehicle {
 public:
  Motorcycle(VehicleInfo info, int volume)
      : Vehicle(std::move(info)), volume_(volume) {}

  VehicleKind Kind() const override {
    return VehicleKind::kMotorcycle;
  }

  const char* Name() const override {
    return "Мотоцикл";
  }

  const char* DetailName() const override {
    return "объём двигателя, см³";
  }

  int Detail() const override {
    return volume_;
  }

 private:
  int volume_;
};

#endif  // LAB17_VEHICLE_H_
```

### main.cpp

```cpp
#include "ConsoleFiles.h"
#include "Vehicle.h"

#include <algorithm>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using Catalog = std::vector<std::unique_ptr<Vehicle>>;
constexpr char kFileHeader[] = "VEHICLES 1";
constexpr int kFirstYear = 1886;
constexpr int kLastYear = 2100;
constexpr long long kMaxPrice = 1000000000000;
constexpr int kMaxPower = 100000;

VehicleKind ReadKind() {
  return static_cast<VehicleKind>(
      ReadNumber("Тип (1 автомобиль, 2 грузовик, 3 мотоцикл): ", 1, 3));
}

struct DetailSpec {
  const char* prompt;
  int max;
};

DetailSpec GetDetailSpec(VehicleKind kind) {
  switch (kind) {
    case VehicleKind::kCar:
      return {"Количество мест: ", 100};
    case VehicleKind::kTruck:
      return {"Грузоподъёмность, кг: ", 1000000};
    case VehicleKind::kMotorcycle:
      return {"Объём двигателя, см³: ", 20000};
  }
  throw std::invalid_argument("Неизвестный тип транспорта");
}

std::unique_ptr<Vehicle> MakeVehicle(VehicleKind kind, VehicleInfo info,
                                     int detail) {
  if (IsBlank(info.brand) || IsBlank(info.model) || info.year < kFirstYear ||
      info.year > kLastYear || info.price < 0 || info.price > kMaxPrice ||
      info.power < 1 || info.power > kMaxPower) {
    throw std::invalid_argument("Некорректные данные транспорта");
  }
  if (detail < 1 || detail > GetDetailSpec(kind).max) {
    throw std::out_of_range("Характеристика транспорта вне диапазона");
  }

  switch (kind) {
    case VehicleKind::kCar:
      return std::make_unique<Car>(std::move(info), detail);
    case VehicleKind::kTruck:
      return std::make_unique<Truck>(std::move(info), detail);
    case VehicleKind::kMotorcycle:
      return std::make_unique<Motorcycle>(std::move(info), detail);
  }
  throw std::invalid_argument("Неизвестный тип транспорта");
}

std::unique_ptr<Vehicle> ReadVehicle() {
  const VehicleKind kind = ReadKind();
  VehicleInfo info{ReadText("Марка: "), ReadText("Модель: "),
                   static_cast<int>(ReadNumber("Год: ", kFirstYear, kLastYear)),
                   ReadNumber("Цена, руб.: ", 0, kMaxPrice),
                   static_cast<int>(ReadNumber("Мощность, л. с.: ", 1,
                                               kMaxPower))};
  const auto spec = GetDetailSpec(kind);
  const int detail = static_cast<int>(ReadNumber(spec.prompt, 1, spec.max));
  return MakeVehicle(kind, std::move(info), detail);
}

template <typename Predicate>
void PrintMatching(const Catalog& catalog, Predicate matches) {
  bool found = false;
  for (std::size_t i = 0; i < catalog.size(); ++i) {
    if (matches(*catalog[i])) {
      std::cout << i + 1 << ". ";
      catalog[i]->Print(std::cout);
      found = true;
    }
  }
  if (!found) {
    std::cout << "Подходящих записей нет.\n";
  }
}

void RemoveVehicle(Catalog& catalog) {
  if (catalog.empty()) {
    throw std::out_of_range("Каталог пуст");
  }
  const auto number = ReadNumber("Номер записи: ", 1,
                                 std::numeric_limits<long long>::max());
  if (static_cast<unsigned long long>(number) > catalog.size()) {
    throw std::out_of_range("Записи с таким номером нет");
  }
  catalog.erase(catalog.begin() + static_cast<std::ptrdiff_t>(number - 1));
  std::cout << "Запись удалена.\n";
}

long long SortValue(const Vehicle& vehicle, long long criterion) {
  const VehicleInfo& info = vehicle.Info();
  switch (criterion) {
    case 1:
      return info.price;
    case 2:
      return info.year;
    default:
      return info.power;
  }
}

void SortCatalog(Catalog& catalog) {
  const auto criterion = ReadNumber("Сортировка (1 цена, 2 год, 3 мощность): ",
                                   1, 3);
  std::stable_sort(catalog.begin(), catalog.end(),
                   [criterion](const auto& first, const auto& second) {
                     return SortValue(*first, criterion) <
                            SortValue(*second, criterion);
                   });
  std::cout << "Каталог отсортирован.\n";
  PrintMatching(catalog, [](const Vehicle&) { return true; });
}

void SearchCatalog(const Catalog& catalog) {
  switch (ReadNumber("Поиск (1 марка, 2 тип, 3 цена): ", 1, 3)) {
    case 1: {
      const auto brand = ReadText("Введите марку: ");
      PrintMatching(catalog, [&](const Vehicle& vehicle) {
        return vehicle.Info().brand == brand;
      });
      break;
    }
    case 2: {
      const auto kind = ReadKind();
      PrintMatching(catalog, [kind](const Vehicle& vehicle) {
        return vehicle.Kind() == kind;
      });
      break;
    }
    case 3: {
      const auto price = ReadNumber("Максимальная цена, руб.: ", 0, kMaxPrice);
      PrintMatching(catalog, [price](const Vehicle& vehicle) {
        return vehicle.Info().price <= price;
      });
      break;
    }
  }
}

void SaveCatalog(const Catalog& catalog) {
  for (;;) {
    const auto name = ReadLine("Файл для сохранения (Enter — отмена): ");
    if (IsBlank(name)) {
      return;
    }
    try {
      SaveTextFile(name, [&](std::ostream& output) {
        output << kFileHeader << '\n';
        for (const auto& vehicle : catalog) {
          vehicle->Save(output);
        }
      });
      std::cout << "Каталог сохранён.\n";
      return;
    } catch (const std::runtime_error& error) {
      std::cout << "Ошибка: " << error.what() << ". Укажите другое имя.\n";
    }
  }
}

Catalog LoadCatalog(const std::string& name) {
  auto input = OpenTextFile(name, kFileHeader);
  Catalog catalog;
  std::string line;
  while (std::getline(input, line)) {
    std::istringstream record(line);
    int kind;
    int detail;
    VehicleInfo info;
    if (!(record >> kind >> info.year >> info.price >> info.power >> detail >>
          std::quoted(info.brand) >> std::quoted(info.model)) ||
        HasExtraFields(record)) {
      throw std::runtime_error("Повреждена запись каталога");
    }
    // Фабрика восстанавливает производный класс по коду из файла.
    catalog.push_back(MakeVehicle(static_cast<VehicleKind>(kind),
                                  std::move(info), detail));
  }
  if (input.bad() || !input.eof()) {
    throw std::runtime_error("Ошибка чтения файла");
  }
  return catalog;
}

void PrintMenu() {
  std::cout << "\n1 Добавить  2 Каталог  3 Удалить  4 Сортировать  5 Поиск\n"
            << "6 Сохранить  7 Загрузить  0 Выход\n";
}

int main() {
  Catalog catalog;
  for (;;) {
    PrintMenu();
    try {
      switch (ReadNumber("Команда: ", 0, 7)) {
        case 0:
          return 0;
        case 1:
          catalog.push_back(ReadVehicle());
          std::cout << "Запись добавлена.\n";
          break;
        case 2:
          PrintMatching(catalog, [](const Vehicle&) { return true; });
          break;
        case 3:
          RemoveVehicle(catalog);
          break;
        case 4:
          SortCatalog(catalog);
          break;
        case 5:
          SearchCatalog(catalog);
          break;
        case 6:
          SaveCatalog(catalog);
          break;
        case 7:
          catalog = LoadCatalog(ReadText("Файл для загрузки: "));
          std::cout << "Каталог загружен.\n";
          break;
      }
    } catch (const EndOfInput&) {
      return 0;
    } catch (const std::exception& error) {
      std::cout << "Ошибка: " << error.what() << '\n';
    }
  }
}
```

## Запуск и проверка

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp -o lab17
./lab17
```

### Данные для демонстрации

| Тип | Марка и модель | Год | Цена, руб. | Мощность, л. с. | Дополнительное поле |
| --- | --- | ---: | ---: | ---: | --- |
| Автомобиль | Toyota Corolla Cross | 2023 | 2 450 000 | 150 | 5 мест |
| Грузовик | КАМАЗ 43118 | 2021 | 4 200 000 | 300 | 10 000 кг |
| Мотоцикл | Honda CB 500 | 2024 | 790 000 | 47 | 471 см³ |

<details>
<summary>Ввод для полного прогона</summary>

```text
abc
99
3
1
1
Toyota
Corolla Cross
2023
2450000
150
5
1
2
КАМАЗ
43118
2021
4200000
300
10000
1
3
Honda
CB 500
2024
790000
47
471
4
1
4
2
4
3
5
1
Toyota
5
2
2
5
3
1000000
3
99
6
missing-dir/demo_vehicles.txt
demo_vehicles.txt
3
1
7
missing.txt
7
demo_vehicles.txt
2
0
```

</details>

Фрагменты вывода без повторов меню

```text
Команда: Ошибка: ожидалось целое число. Повторите ввод.
Команда: Ошибка: допустимый диапазон: 0–7. Повторите ввод.
Команда: Ошибка: Каталог пуст
Команда: Сортировка (1 цена, 2 год, 3 мощность): Каталог отсортирован.
1. Мотоцикл | Honda CB 500 | 2024 | 790000 руб. | 47 л. с. | объём двигателя, см³: 471
2. Автомобиль | Toyota Corolla Cross | 2023 | 2450000 руб. | 150 л. с. | мест: 5
3. Грузовик | КАМАЗ 43118 | 2021 | 4200000 руб. | 300 л. с. | грузоподъёмность, кг: 10000
Команда: Сортировка (1 цена, 2 год, 3 мощность): Каталог отсортирован.
1. Грузовик | КАМАЗ 43118 | 2021 | 4200000 руб. | 300 л. с. | грузоподъёмность, кг: 10000
2. Автомобиль | Toyota Corolla Cross | 2023 | 2450000 руб. | 150 л. с. | мест: 5
3. Мотоцикл | Honda CB 500 | 2024 | 790000 руб. | 47 л. с. | объём двигателя, см³: 471
Команда: Сортировка (1 цена, 2 год, 3 мощность): Каталог отсортирован.
1. Мотоцикл | Honda CB 500 | 2024 | 790000 руб. | 47 л. с. | объём двигателя, см³: 471
2. Автомобиль | Toyota Corolla Cross | 2023 | 2450000 руб. | 150 л. с. | мест: 5
3. Грузовик | КАМАЗ 43118 | 2021 | 4200000 руб. | 300 л. с. | грузоподъёмность, кг: 10000
Команда: Поиск (1 марка, 2 тип, 3 цена): Введите марку: 2. Автомобиль | Toyota Corolla Cross | 2023 | 2450000 руб. | 150 л. с. | мест: 5
Команда: Поиск (1 марка, 2 тип, 3 цена): Тип (1 автомобиль, 2 грузовик, 3 мотоцикл): 3. Грузовик | КАМАЗ 43118 | 2021 | 4200000 руб. | 300 л. с. | грузоподъёмность, кг: 10000
Команда: Поиск (1 марка, 2 тип, 3 цена): Максимальная цена, руб.: 1. Мотоцикл | Honda CB 500 | 2024 | 790000 руб. | 47 л. с. | объём двигателя, см³: 471
Команда: Номер записи: Ошибка: Записи с таким номером нет
Команда: Файл для сохранения (Enter — отмена): Ошибка: Не удалось подготовить запись в missing-dir/demo_vehicles.txt. Укажите другое имя.
Файл для сохранения (Enter — отмена): Каталог сохранён.
Команда: Номер записи: Запись удалена.
Команда: Файл для загрузки: Ошибка: Не удалось открыть файл missing.txt
Команда: Файл для загрузки: Каталог загружен.
```

Содержимое `demo_vehicles.txt` после сохранения

```text
VEHICLES 1
3 2024 790000 47 471 "Honda" "CB 500"
1 2023 2450000 150 5 "Toyota" "Corolla Cross"
2 2021 4200000 300 10000 "КАМАЗ" "43118"
```

### Сценарий показа на 5–7 минут

1. Запустить программу и добавить по одному объекту каждого типа. Показать общий список и отдельные поля транспорта.
2. Отсортировать по цене, затем по году. Выполнить один поиск, например по максимальной цене 1 000 000 руб.
3. Сохранить каталог, удалить одну запись и загрузить каталог из файла. Проверить, что запись вернулась.
4. Ввести нечисловую команду или загрузить отсутствующий файл. Показать сообщение об ошибке и продолжить работу.
5. По диаграмме объяснить, что хранится в `Vehicle`, какие методы вызываются у наследников и как фабрика восстанавливает объекты из файла.

## Обработка ошибок и сложность

| Ситуация | Исключение | Действие |
| --- | --- | --- |
| Вместо числа введён текст | `std::invalid_argument` | Сообщение и повтор того же запроса |
| Число выходит за допустимые границы | `std::out_of_range` | Сообщение и повтор запроса |
| Удаление из пустого каталога или неверный номер | `std::out_of_range` | Сообщение и возврат в меню |
| Ошибка открытия или чтения, неверный заголовок | `std::runtime_error` | Сообщение, каталог сохраняет прежнее состояние |
| Ошибка записи файла | `std::runtime_error` | Запрос другого имени. Пустой ввод отменяет сохранение |

Поиск и вывод занимают `O(n)` обходов записей, удаление сдвигает до `n−1` указателей. Сортировка обычно занимает `O(n log n)` сравнений с доступной вспомогательной памятью. Время чтения и записи зависит от размера файла.

## Контрольные вопросы

1. **Что такое сериализация?** Перевод состояния объекта в данные, которые можно сохранить и затем загрузить.
2. **Какие способы есть в C++?** Запись собственного текстового или двоичного формата через потоки, а также применение библиотек для форматов вроде JSON.
3. **Плюсы и минусы текста.** Его можно прочитать и исправить вручную. Он обычно занимает больше места и требует разбора строк.
4. **Плюсы и минусы двоичного формата.** Он часто компактнее и быстрее читается. Нужны явные правила для размеров полей, порядка байтов и версий.
5. **Что такое исключение?** Способ передать информацию об ошибке обработчику и прервать текущее вычисление.
6. **Как работают `try`, `throw`, `catch`?** `try` оборачивает проверяемую часть, `throw` выбрасывает исключение, `catch` обрабатывает исключение подходящего типа.
7. **Чем отличаются два распространённых обработчика?** `catch (const std::exception& e)` принимает стандартную иерархию исключений и даёт доступ к `what()`. `catch (...)` принимает любой тип.
8. **Примеры стандартных исключений.** `std::invalid_argument`, `std::out_of_range`, `std::runtime_error`, `std::bad_alloc`.
9. **Как создать свой тип исключения?** Например, унаследоваться от `std::runtime_error` и передать сообщение в базовый конструктор.
10. **Почему деструктор не должен бросать исключение?** Он может выполняться при раскрутке стека из-за уже активного исключения. Выход второго исключения из деструктора приводит к `std::terminate`.
11. **Как обработать ошибочный ввод?** Прочитать строку, преобразовать её в число, проверить диапазон и перехватить ошибку на уровне повторного запроса.
12. **Как обработать ошибки файла?** Проверить состояние потока после открытия, чтения и записи. При ошибке выбросить исключение и обработать его в меню.
13. **Что такое RAII?** Ресурс принадлежит объекту, который освобождает его в деструкторе. При исключении поток закроется, а `unique_ptr` освободит свои объекты.
14. **Как обработать `std::bad_alloc`?** Если можно продолжить работу, сообщить о нехватке памяти и отказаться от текущей операции. Если восстановление невозможно, нужно завершить программу корректно.
15. **Где здесь используются исключения?** При ошибках числового ввода, выборе отсутствующей записи, недоступном файле и повреждённом формате.

## Вывод

Каталог выполняет сортировку и поиск по каждому критерию варианта. Сохранённые записи восстанавливаются с исходными типами, а после ошибок ввода и файла меню продолжает работать.

## Репозиторий

[Алгоритмы и структуры данных](https://github.com/magatem1984-glitch/algorithms-and-data-structures-2-course-)
