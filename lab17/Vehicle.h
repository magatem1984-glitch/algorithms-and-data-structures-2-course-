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
