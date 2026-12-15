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
