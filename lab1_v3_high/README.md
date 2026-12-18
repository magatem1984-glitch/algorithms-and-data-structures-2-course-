# Лабораторная работа № 1

## Композиция и агрегация классов. Статические члены

**Вуз** — Северо-Кавказский федеральный университет  
**Направление** — Программная инженерия, 2 курс  
**Учебный год** — 2026/2027  
**Выполнил** — Темирханов Магомед Закриевич  
**Группа** — ПИЖ-б-о-25-1  
**Вариант** — 3, продвинутый уровень  
**Язык программирования** — C++17

## 1. Цель работы

Реализовать систему учёта сотрудников на C++. Разобраться, как время жизни объектов зависит от владения, и применить статический счётчик и паттерн «Одиночка».

## 2. Теоретическая часть

**Композиция** — отношение, при котором целое владеет частью. В программе `Employee` содержит поле `position_` типа `Position`. Оно создаётся и уничтожается вместе с сотрудником.

**Агрегация** — отношение, при котором часть может существовать самостоятельно. `Company` хранит сотрудников через `std::weak_ptr<Employee>`, а владение остаётся у `std::shared_ptr` в `main()`. Метод `lock()` возвращает временный `shared_ptr`, если сотрудник ещё существует. Просроченные ссылки не учитываются в статистике.

**Статическое поле** `live_count_` общее для всех объектов `Employee`. Конструктор увеличивает счётчик после проверки зарплаты, а деструктор уменьшает его. Метод `getLiveCount()` возвращает число живых объектов.

**Singleton** реализован через локальный статический объект в `Company::getInstance()`. Закрытый конструктор и запрет копирования ограничивают создание экземпляров. Каждый вызов `getInstance()` возвращает ссылку на одну и ту же компанию.

## 3. Постановка задачи

Реализовать систему учёта сотрудников. Класс `Company` реализовать как Singleton и связать его с классом `Employee` отношением агрегации. Реализовать подсчёт сотрудников и средней зарплаты. Продемонстрировать работу статического счётчика, единственного экземпляра компании и независимого времени жизни сотрудников.

## 4. Листинг программы

### `main.cpp`

```cpp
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
```

## 5. Результаты работы программы

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic main.cpp -o lab1
./lab1
```

![Результат сборки и запуска программы](result.png)

| Этап | Сотрудников в компании | Живых объектов `Employee` | Средняя зарплата, руб. |
|---|---:|---:|---:|
| До добавления сотрудников | 0 | 0 | 0.00 |
| После добавления Ивана и Марии | 2 | 2 | 70000.00 |
| После увеличения зарплаты Ивана | 2 | 2 | 75000.00 |
| После удаления Ивана из компании | 1 | 2 | 80000.00 |
| После выхода из блока | 0 | 0 | 0.00 |

## 6. Анализ результатов

Два вызова `Company::getInstance()` вернули ссылки на один объект. Повторное добавление сотрудника и добавление пустого указателя были отклонены.

После удаления Ивана из списка в компании осталась только Мария, поэтому средняя зарплата стала равна 80 000 рублей. Иван при этом остался живым объектом, поскольку `first` продолжал владеть им. При выходе из блока оба владельца уничтожились, статический счётчик стал равен нулю, а оставшаяся слабая ссылка на Марию перестала учитываться компанией.

`getEmployeeCount()` и `getAverageSalary()` перебирают список компании за O(n) времени, где n — число записей в списке. Дополнительная память для этих операций составляет O(1). Статический счётчик читается за O(1).

## 7. Ответы на контрольные вопросы

1. **Что такое композиция?** Это связь, при которой целое владеет частью. Например, `Employee` содержит объект `Position`, который уничтожается вместе с сотрудником.
2. **Что такое агрегация?** Это связь «целое — часть», при которой часть живёт независимо. `Company` может убрать сотрудника из списка, а владелец сотрудника продолжит с ним работать.
3. **Как реализовать композицию в C++?** Часть можно хранить по значению, например `Position position_;`. Если часть выделяется динамически, единоличное владение можно выразить через `std::unique_ptr`.
4. **Как реализовать агрегацию в C++?** Целое хранит невладеющие ссылки на внешние объекты. Здесь это `std::vector<std::weak_ptr<Employee>>`, который позволяет проверить, существует ли сотрудник.
5. **Как различается время жизни частей?** При композиции вложенная часть уничтожается вместе с целым. При агрегации время жизни части определяется её владельцем.
6. **Что такое статическое поле?** Это поле, общее для всех объектов класса. У обычного поля каждый объект хранит собственное значение.
7. **Как объявить и определить статическое поле?** В C++17 `inline static std::size_t live_count_ = 0;` внутри класса одновременно объявляет и определяет поле. Оно имеет статическое время хранения.
8. **Что такое статический метод?** Это метод, который можно вызвать через имя класса. У него нет `this`, поэтому доступ к нестатическому полю требует явно указанного объекта.
9. **Для чего нужен статический счётчик?** Он позволяет учитывать число объектов. Чтобы считать живые объекты, счётчик увеличивают в конструкторе и уменьшают в деструкторе.
10. **Что такое Singleton?** Это паттерн, который предоставляет единственный экземпляр класса и общую точку доступа к нему.
11. **Как запретить копирование объекта?** Объявить конструктор копирования и копирующий оператор присваивания с `= delete`.
12. **В каком порядке создаются и уничтожаются части?** Поля создаются в порядке объявления до выполнения тела конструктора. При уничтожении сначала выполняется тело деструктора, после чего поля уничтожаются в обратном порядке.
13. **Можно ли изменить статическое поле из обычного метода?** Да. Конструктор `Employee` увеличивает `live_count_`, а деструктор уменьшает его.
14. **Зачем определять статическое поле вне класса?** Объявление обычного `static`-поля внутри класса обычно не является определением. В C++17 можно использовать `inline static` и дать определение сразу внутри класса.
15. **Когда выбирать композицию и агрегацию?** Композиция подходит, когда целое отвечает за время жизни части. Агрегация подходит, когда целому нужна связь с объектом, который принадлежит другому владельцу.

## 8. Вывод

Реализовал систему учёта сотрудников с единственным экземпляром компании. Проверил, что исключение сотрудника из списка компании не уничтожает его, а статический счётчик меняется при создании и уничтожении объектов. При расчёте средней зарплаты компания учитывает только живых сотрудников из своего списка.

[Git-репозиторий с лабораторными работами](https://github.com/magatem1984-glitch/algorithms-and-data-structures-2-course-)
