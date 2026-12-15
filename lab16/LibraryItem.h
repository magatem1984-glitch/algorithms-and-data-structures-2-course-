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
