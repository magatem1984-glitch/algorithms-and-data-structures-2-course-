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
