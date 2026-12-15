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
