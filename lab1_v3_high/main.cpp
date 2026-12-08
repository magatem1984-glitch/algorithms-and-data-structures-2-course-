#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

class Employee {
 public:
  Employee(std::string name, std::string position, double salary)
      : name_(std::move(name)), position_{std::move(position)} {
    setSalary(salary);
    ++live_count_;
  }

  Employee(const Employee&) = delete;
  Employee& operator=(const Employee&) = delete;

  ~Employee() {
    --live_count_;
  }

  const std::string& getName() const {
    return name_;
  }

  const std::string& getPosition() const {
    return position_.title;
  }

  double getSalary() const {
    return salary_;
  }

  void setSalary(double salary) {
    if (!std::isfinite(salary) || salary < 0) {
      throw std::invalid_argument("Зарплата должна быть конечной и неотрицательной");
    }
    salary_ = salary;
  }

  static std::size_t getLiveCount() {
    return live_count_;
  }

 private:
  struct Position {
    std::string title;
  };

  std::string name_;
  Position position_;  // Должность хранится внутри объекта сотрудника.
  double salary_ = 0;
  inline static std::size_t live_count_ = 0;
};

class Company {
 public:
  static Company& getInstance() {
    static Company company;
    return company;
  }

  Company(const Company&) = delete;
  Company& operator=(const Company&) = delete;

  bool addEmployee(const std::shared_ptr<Employee>& employee) {
    if (!employee) {
      return false;
    }

    // Удаляем записи об уже уничтоженных сотрудниках и проверяем дубликат.
    employees_.erase(
        std::remove_if(employees_.begin(), employees_.end(),
                       [](const std::weak_ptr<Employee>& link) {
                         return link.expired();
                       }),
        employees_.end());

    for (const auto& link : employees_) {
      if (link.lock() == employee) {
        return false;
      }
    }

    employees_.push_back(employee);
    return true;
  }

  bool removeEmployee(const Employee& employee) {
    const auto it = std::find_if(
        employees_.begin(), employees_.end(),
        [&employee](const std::weak_ptr<Employee>& link) {
          return link.lock().get() == &employee;
        });

    if (it == employees_.end()) {
      return false;
    }
    employees_.erase(it);
    return true;
  }

  std::size_t getEmployeeCount() const {
    return std::count_if(
        employees_.begin(), employees_.end(),
        [](const std::weak_ptr<Employee>& link) {
          return !link.expired();
        });
  }

  double getAverageSalary() const {
    double average = 0;
    std::size_t count = 0;

    for (const auto& link : employees_) {
      if (const auto employee = link.lock()) {
        // Обновляем среднее без накопления большой суммы.
        ++count;
        average += (employee->getSalary() - average) / count;
      }
    }
    return average;
  }

 private:
  Company() = default;
  ~Company() = default;

  // Слабые ссылки позволяют компании учитывать сотрудников без владения ими.
  std::vector<std::weak_ptr<Employee>> employees_;
};

void printStatistics(const Company& company) {
  std::cout << "В компании: " << company.getEmployeeCount() << '\n'
            << "Живых объектов Employee: " << Employee::getLiveCount() << '\n'
            << "Средняя зарплата: " << company.getAverageSalary() << " руб.\n";
}

int main() {
  std::cout << std::fixed << std::setprecision(2);

  auto& company = Company::getInstance();
  auto& same_company = Company::getInstance();
  std::cout << "Один экземпляр компании: "
            << (&company == &same_company ? "да" : "нет") << '\n';

  printStatistics(company);

  {
    auto first = std::make_shared<Employee>("Иван", "Инженер", 60000);
    auto second = std::make_shared<Employee>("Мария", "Аналитик", 80000);

    company.addEmployee(first);
    company.addEmployee(second);

    std::cout << "\nПосле добавления сотрудников:\n";
    printStatistics(company);

    std::cout << "Повторное добавление отклонено: "
              << (!company.addEmployee(first) ? "да" : "нет") << '\n';
    std::cout << "Пустой указатель отклонён: "
              << (!company.addEmployee(nullptr) ? "да" : "нет") << '\n';

    first->setSalary(70000);
    std::cout << "\nПосле изменения зарплаты:\n";
    printStatistics(company);

    company.removeEmployee(*first);
    std::cout << "\nПосле удаления из компании:\n";
    printStatistics(company);
    std::cout << first->getName() << " (" << first->getPosition()
              << ") по-прежнему существует.\n";
  }

  std::cout << "\nПосле выхода из блока:\n";
  printStatistics(company);
}