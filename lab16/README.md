# Лабораторная работа № 16

## Проектирование иерархии классов. Система управления библиотекой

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

Спроектировать и реализовать иерархию классов с наследованием и полиморфизмом на примере библиотеки.

## Постановка задачи

Продвинутый вариант 3 — система управления библиотекой. Каталог хранит книги, журналы и DVD. Через меню нужно добавлять экземпляры, просматривать каталог, выдавать и принимать возврат. Каталог и сведения о выдаче сохраняются в текстовый файл и восстанавливаются из него.

## Идея решения

`LibraryItem` — абстрактный базовый класс. Он хранит название, год и имя читателя. Пустое имя означает, что экземпляр в наличии. `Book` добавляет автора, `Magazine` — номер выпуска, `Dvd` — длительность. При выводе через базовый указатель вызываются методы конкретного типа. Виртуальный деструктор обеспечивает правильное уничтожение экземпляров через этот же указатель.

Одна фабрика `MakeItem` создаёт нужный класс и при добавлении из меню, и при чтении файла. Благодаря этому полиморфный каталог можно восстановить по коду типа. Пустой каталог, неверный номер, повторная выдача и возврат невыданного экземпляра обрабатываются отдельно. При ошибке загрузки прежний каталог доступен дальше.

![Диаграмма классов библиотеки](uml.svg)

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

### LibraryItem.h

```cpp
#ifndef LAB16_LIBRARY_ITEM_H_
#define LAB16_LIBRARY_ITEM_H_

#include <iomanip>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>

enum class ItemKind { kBook = 1, kMagazine, kDvd };

struct ItemInfo {
  std::string title;
  int year;
  std::string reader;
};

class LibraryItem {
 public:
  explicit LibraryItem(ItemInfo info) : info_(std::move(info)) {}

  virtual ~LibraryItem() = default;
  virtual ItemKind Kind() const = 0;
  virtual const char* Name() const = 0;
  virtual const char* DetailName() const = 0;
  virtual std::string Detail() const = 0;

  void Borrow(std::string reader) {
    if (!info_.reader.empty()) {
      throw std::logic_error("Экземпляр уже выдан");
    }
    info_.reader = std::move(reader);
  }

  void Return() {
    if (info_.reader.empty()) {
      throw std::logic_error("Экземпляр уже в библиотеке");
    }
    info_.reader.clear();
  }

  void Print(std::ostream& out) const {
    out << Name() << " | " << info_.title << " | " << info_.year
        << " | " << DetailName() << ": " << Detail() << " | ";
    if (info_.reader.empty()) {
      out << "в наличии\n";
    } else {
      out << "выдано: " << info_.reader << '\n';
    }
  }

  void Save(std::ostream& out) const {
    out << static_cast<int>(Kind()) << ' ' << info_.year << ' '
        << std::quoted(info_.title) << ' ' << std::quoted(info_.reader)
        << ' ' << std::quoted(Detail()) << '\n';
  }

 private:
  ItemInfo info_;
};

class Book final : public LibraryItem {
 public:
  Book(ItemInfo info, std::string author)
      : LibraryItem(std::move(info)), author_(std::move(author)) {}

  ItemKind Kind() const override {
    return ItemKind::kBook;
  }

  const char* Name() const override {
    return "Книга";
  }

  const char* DetailName() const override {
    return "автор";
  }

  std::string Detail() const override {
    return author_;
  }

 private:
  std::string author_;
};

class Magazine final : public LibraryItem {
 public:
  Magazine(ItemInfo info, int issue)
      : LibraryItem(std::move(info)), issue_(issue) {}

  ItemKind Kind() const override {
    return ItemKind::kMagazine;
  }

  const char* Name() const override {
    return "Журнал";
  }

  const char* DetailName() const override {
    return "номер выпуска";
  }

  std::string Detail() const override {
    return std::to_string(issue_);
  }

 private:
  int issue_;
};

class Dvd final : public LibraryItem {
 public:
  Dvd(ItemInfo info, int minutes)
      : LibraryItem(std::move(info)), minutes_(minutes) {}

  ItemKind Kind() const override {
    return ItemKind::kDvd;
  }

  const char* Name() const override {
    return "DVD";
  }

  const char* DetailName() const override {
    return "минут";
  }

  std::string Detail() const override {
    return std::to_string(minutes_);
  }

 private:
  int minutes_;
};

#endif  // LAB16_LIBRARY_ITEM_H_
```

### main.cpp

```cpp
#include "ConsoleFiles.h"
#include "LibraryItem.h"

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

using Library = std::vector<std::unique_ptr<LibraryItem>>;
constexpr char kFileHeader[] = "LIBRARY 1";
constexpr int kLastYear = 2100;
constexpr int kMaxDetail = 100000;

// Фабрика используется при добавлении с клавиатуры и при чтении файла.
std::unique_ptr<LibraryItem> MakeItem(ItemKind kind, ItemInfo info,
                                      const std::string& detail) {
  if (IsBlank(info.title) || info.year < 1 || info.year > kLastYear ||
      (!info.reader.empty() && IsBlank(info.reader))) {
    throw std::invalid_argument("Неверные данные экземпляра");
  }

  switch (kind) {
    case ItemKind::kBook:
      if (IsBlank(detail)) {
        throw std::invalid_argument("У книги должен быть автор");
      }
      return std::make_unique<Book>(std::move(info), detail);
    case ItemKind::kMagazine:
      return std::make_unique<Magazine>(
          std::move(info), static_cast<int>(ParseNumber(detail, 1, kMaxDetail)));
    case ItemKind::kDvd:
      return std::make_unique<Dvd>(
          std::move(info), static_cast<int>(ParseNumber(detail, 1, kMaxDetail)));
  }
  throw std::invalid_argument("Неизвестный тип экземпляра");
}

std::unique_ptr<LibraryItem> ReadNewItem() {
  const auto kind =
      static_cast<ItemKind>(ReadNumber("Тип (1 книга, 2 журнал, 3 DVD): ", 1, 3));
  ItemInfo info{ReadText("Название: "),
                static_cast<int>(ReadNumber("Год: ", 1, kLastYear)), ""};
  std::string detail;
  if (kind == ItemKind::kBook) {
    detail = ReadText("Автор: ");
  } else {
    const char* prompt = kind == ItemKind::kMagazine
                             ? "Номер выпуска: "
                             : "Длительность в минутах: ";
    detail = std::to_string(ReadNumber(prompt, 1, kMaxDetail));
  }
  return MakeItem(kind, std::move(info), detail);
}

void PrintLibrary(const Library& library) {
  if (library.empty()) {
    std::cout << "Каталог пуст.\n";
  }
  for (std::size_t i = 0; i < library.size(); ++i) {
    std::cout << i + 1 << ". ";
    library[i]->Print(std::cout);
  }
}

LibraryItem& SelectItem(Library& library) {
  if (library.empty()) {
    throw std::out_of_range("Каталог пуст");
  }
  const auto number = ReadNumber("Номер экземпляра: ", 1,
                                 std::numeric_limits<long long>::max());
  if (static_cast<unsigned long long>(number) > library.size()) {
    throw std::out_of_range("Такого экземпляра нет");
  }
  return *library[static_cast<std::size_t>(number - 1)];
}

void SaveLibrary(const Library& library) {
  for (;;) {
    const std::string name = ReadLine("Файл для сохранения (Enter — отмена): ");
    if (IsBlank(name)) {
      return;
    }
    try {
      SaveTextFile(name, [&](std::ostream& output) {
        output << kFileHeader << '\n';
        for (const auto& item : library) {
          item->Save(output);
        }
      });
      std::cout << "Каталог сохранён.\n";
      return;
    } catch (const std::runtime_error& error) {
      std::cout << "Ошибка: " << error.what() << ". Укажите другое имя.\n";
    }
  }
}

Library LoadLibrary(const std::string& name) {
  auto input = OpenTextFile(name, kFileHeader);
  Library library;
  std::string line;
  while (std::getline(input, line)) {
    std::istringstream record(line);
    int kind;
    ItemInfo info;
    std::string detail;
    if (!(record >> kind >> info.year >> std::quoted(info.title) >>
          std::quoted(info.reader) >> std::quoted(detail)) ||
        HasExtraFields(record)) {
      throw std::runtime_error("Повреждена запись каталога");
    }
    library.push_back(
        MakeItem(static_cast<ItemKind>(kind), std::move(info), detail));
  }
  if (input.bad() || !input.eof()) {
    throw std::runtime_error("Ошибка чтения файла");
  }
  return library;
}

void PrintMenu() {
  std::cout << "\n1 Добавить  2 Каталог  3 Выдать  4 Принять возврат\n"
            << "5 Сохранить  6 Загрузить  0 Выход\n";
}

int main() {
  Library library;
  for (;;) {
    PrintMenu();
    try {
      switch (ReadNumber("Команда: ", 0, 6)) {
        case 0:
          return 0;
        case 1:
          library.push_back(ReadNewItem());
          std::cout << "Экземпляр добавлен.\n";
          break;
        case 2:
          PrintLibrary(library);
          break;
        case 3: {
          auto& item = SelectItem(library);
          item.Borrow(ReadText("Имя читателя: "));
          std::cout << "Выдача записана.\n";
          break;
        }
        case 4:
          SelectItem(library).Return();
          std::cout << "Возврат записан.\n";
          break;
        case 5:
          SaveLibrary(library);
          break;
        case 6:
          library = LoadLibrary(ReadText("Файл для загрузки: "));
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
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp -o lab16
./lab16
```

Проверочный ввод добавляет экземпляры всех трёх типов, выдаёт книгу, сохраняет каталог, принимает книгу обратно и загружает состояние из файла `demo_library.txt`.

```text
1
1
Алгоритмы на практике
2024
Иван Петров
1
2
Наука и жизнь
2025
7
1
3
История техники
2020
85
3
1
Магомед
2
5
demo_library.txt
4
1
2
6
demo_library.txt
2
0
```

Фрагменты вывода без повторов меню

```text
Команда: Номер экземпляра: Имя читателя: Выдача записана.
Команда: 1. Книга | Алгоритмы на практике | 2024 | автор: Иван Петров | выдано: Магомед
2. Журнал | Наука и жизнь | 2025 | номер выпуска: 7 | в наличии
3. DVD | История техники | 2020 | минут: 85 | в наличии
Команда: Файл для сохранения (Enter — отмена): Каталог сохранён.
Команда: Номер экземпляра: Возврат записан.
Команда: 1. Книга | Алгоритмы на практике | 2024 | автор: Иван Петров | в наличии
2. Журнал | Наука и жизнь | 2025 | номер выпуска: 7 | в наличии
3. DVD | История техники | 2020 | минут: 85 | в наличии
Команда: Файл для загрузки: Каталог загружен.
Команда: 1. Книга | Алгоритмы на практике | 2024 | автор: Иван Петров | выдано: Магомед
2. Журнал | Наука и жизнь | 2025 | номер выпуска: 7 | в наличии
3. DVD | История техники | 2020 | минут: 85 | в наличии
```

Содержимое файла после сохранения

```text
LIBRARY 1
1 2024 "Алгоритмы на практике" "Магомед" "Иван Петров"
2 2025 "Наука и жизнь" "" "7"
3 2020 "История техники" "" "85"
```

При чтении сначала проверяется заголовок `LIBRARY 1`. В каждой строке задаются тип, год, название, читатель и дополнительное поле. Кавычки позволяют хранить названия и имена с пробелами. Повторный запуск с загрузкой файла восстанавливает выдачу книги.

Поиск экземпляра по его номеру в векторе стоит `O(1)`. Вывод, сохранение и загрузка проходят по всему каталогу. Их время зависит от числа экземпляров и длины текстовых полей.

## Контрольные вопросы

1. **Что такое наследование?** Производный класс получает интерфейс и допустимые члены базового класса. В C++ бывает одиночное и множественное наследование, а доступ задаётся как `public`, `protected` или `private`.
2. **Что такое открытое наследование?** Сохраняет открытый интерфейс базового класса и выражает отношение «является». Книга является экземпляром библиотеки.
3. **Что такое виртуальный метод?** Метод, реализация которого при вызове через базовый указатель выбирается по фактическому типу объекта.
4. **Что такое абстрактный класс?** Класс, у которого остаётся хотя бы один чисто виртуальный метод. Чисто виртуальный метод объявляется через `= 0`, а объект абстрактного класса создать нельзя.
5. **Зачем нужен виртуальный деструктор?** При удалении через указатель на базовый класс он обеспечивает вызов деструктора производного объекта.
6. **Что такое позднее связывание?** Выбор реализации виртуального метода во время выполнения по динамическому типу.
7. **Как переопределить метод?** Объявить в наследнике метод с совпадающей сигнатурой. `override` позволяет компилятору проверить, что переопределение действительно выполнено.
8. **Что такое RTTI и `dynamic_cast`?** RTTI хранит сведения о типах во время выполнения. Проверяемое приведение указателя на полиморфный объект возвращает `nullptr`, если объект нужного типа отсутствует. Для ссылок при неудаче возникает `std::bad_cast`.
9. **Как явно вызвать метод родителя?** Указать имя класса, например `LibraryItem::Print(out)`.
10. **Что такое UML-диаграмма классов?** Схема классов, полей, методов и связей. Наследование показывает линия с пустым треугольником со стороны базового класса.
11. **Что такое «Стратегия»?** Способ передать взаимозаменяемый алгоритм через общий интерфейс, например разные правила сортировки каталога.
12. **Как виртуальный деструктор работает в этом проекте?** Вектор владеет объектами через `unique_ptr<LibraryItem>`. При удалении указателя сначала уничтожается экземпляр производного класса, затем его базовая часть.

## Вывод

Три разных типа экземпляров хранятся в одной коллекции. По одному меню можно выдавать и возвращать любой из них. Сохранение и загрузка восстанавливают как сами экземпляры, так и состояние выдачи.

## Репозиторий

[Алгоритмы и структуры данных](https://github.com/magatem1984-glitch/algorithms-and-data-structures-2-course-)
