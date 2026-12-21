#include <iostream>
#include <fstream>
#include <memory>
#include <vector>
#include <string>
#include <iomanip>
#include <limits>

using namespace std;

// Используем стандартное пространство имён, чтобы не писать std:: перед каждым типом.

// Абстрактный базовый класс номера отеля.
class Room {
protected:
    int number;              // Уникальный номер комнаты в отеле.
    double pricePerNight;    // Стоимость одной ночи проживания.
    bool occupied;           // true, если номер уже забронирован.
public:
    // При создании нового номера он изначально считается свободным.
    Room(int n, double price) : number(n), pricePerNight(price), occupied(false) {}
    // Виртуальный деструктор нужен для корректного удаления наследников через Room*.
    virtual ~Room() = default;

    int getNumber() const { return number; }
    double getPrice() const { return pricePerNight; }
    bool isOccupied() const { return occupied; }
    void setOccupied(bool value) { occupied = value; }

    // Производные классы определяют свой тип номера.
    // Чисто виртуальные методы заставляют каждый тип номера задать свои характеристики.
    virtual string getType() const = 0;
    virtual string getExtraInfo() const = 0;
    virtual int getDetail() const = 0; // Дополнительное поле для сохранения номера.

    // Общий вывод использует виртуальные методы, поэтому детали зависят от реального типа номера.
    virtual void printInfo() const {
        cout << "Номер " << number << " | " << getType()
             << " | " << fixed << setprecision(2) << pricePerNight << " руб./ночь"
             << " | " << (occupied ? "занят" : "свободен")
             << " | " << getExtraInfo() << '\n';
    }
};

// Стандартный номер.
// StandardRoom наследует общие данные Room и добавляет количество кроватей.
class StandardRoom : public Room {
    int beds;
public:
    StandardRoom(int n, double price, int bedsCount)
        : Room(n, price), beds(bedsCount) {}
    string getType() const override { return "Стандарт"; }
    string getExtraInfo() const override { return "Кроватей: " + to_string(beds); }
    int getDetail() const override { return beds; }
};

// Номер повышенной комфортности.
// DeluxeRoom описывает номер люкс и хранит признак наличия балкона.
class DeluxeRoom : public Room {
    bool hasBalcony;
public:
    DeluxeRoom(int n, double price, bool balcony)
        : Room(n, price), hasBalcony(balcony) {}
    string getType() const override { return "Люкс"; }
    string getExtraInfo() const override {
        return hasBalcony ? "Есть балкон" : "Без балкона";
    }
    int getDetail() const override { return hasBalcony ? 1 : 0; }
};

// Фабрика создаёт конкретный тип номера по выбранному типу.
// Фабрика скрывает от остальной программы детали создания конкретных номеров.
class RoomFactory {
public:
    // По коду типа выбирается нужный производный класс. unique_ptr управляет памятью автоматически.
    static unique_ptr<Room> createRoom(int type, int number, double price, int detail) {
        if (type == 1) return make_unique<StandardRoom>(number, price, detail);
        if (type == 2) return make_unique<DeluxeRoom>(number, price, detail != 0);
        return nullptr;
    }
};

// Абстрактный базовый класс дополнительной услуги.
// Общий интерфейс всех дополнительных услуг отеля.
class Service {
public:
    virtual ~Service() = default;
    virtual string getName() const = 0;
    virtual double getCost() const = 0;
};

class BreakfastService : public Service {
public:
    string getName() const override { return "Завтрак"; }
    double getCost() const override { return 500.0; }
};

class TransferService : public Service {
public:
    string getName() const override { return "Трансфер"; }
    double getCost() const override { return 1200.0; }
};

class LaundryService : public Service {
public:
    string getName() const override { return "Стирка"; }
    double getCost() const override { return 350.0; }
};

// Фабрика услуг избавляет меню от прямого создания конкретных классов.
// Фабрика услуг возвращает объект выбранной услуги через общий интерфейс Service.
class ServiceFactory {
public:
    static unique_ptr<Service> createService(int choice) {
        if (choice == 1) return make_unique<BreakfastService>();
        if (choice == 2) return make_unique<TransferService>();
        if (choice == 3) return make_unique<LaundryService>();
        return nullptr;
    }
};

// Стратегия расчёта стоимости проживания.
// Стратегия задаёт общий интерфейс для разных способов расчёта проживания.
class PricingStrategy {
public:
    virtual ~PricingStrategy() = default;
    virtual double calculate(double pricePerNight, int days) const = 0;
};

// Обычный расчёт: цена за ночь умножается на количество ночей.
class RegularPricing : public PricingStrategy {
public:
    double calculate(double pricePerNight, int days) const override {
        return pricePerNight * days;
    }
};

// Отдельная стратегия применяется для длительного проживания.
class LongStayPricing : public PricingStrategy {
public:
    // При проживании от 7 ночей предоставляется скидка 10%.
    double calculate(double pricePerNight, int days) const override {
        double total = pricePerNight * days;
        return days >= 7 ? total * 0.90 : total;
    }
};

// Данные одного бронирования.
// Бронирование связывает гостя, номер, срок проживания и выбранные услуги.
struct Booking {
    string guestName;
    int roomNumber;
    int days;
    vector<unique_ptr<Service>> services;

    Booking(string guest, int room, int stay)
        : guestName(move(guest)), roomNumber(room), days(stay) {}

    // Суммируем стоимость всех услуг, добавленных к этому бронированию.
    double servicesCost() const {
        double total = 0;
        for (const auto& service : services) total += service->getCost();
        return total;
    }
};

// Класс Hotel управляет коллекциями номеров и бронирований.
class Hotel {
    vector<unique_ptr<Room>> rooms;
    vector<Booking> bookings;

    // Поиск номера по его идентификатору; nullptr означает, что номер не найден.
    Room* findRoom(int number) const {
        for (const auto& room : rooms)
            if (room->getNumber() == number) return room.get();
        return nullptr;
    }

public:
    // Добавляем номер только если объект существует и такой номер ещё не зарегистрирован.
    void addRoom(unique_ptr<Room> room) {
        if (room && !findRoom(room->getNumber())) rooms.push_back(move(room));
        else cout << "Номер с таким номером уже существует.\n";
    }

    void showRooms() const {
        cout << "\n--- Номера отеля ---\n";
        if (rooms.empty()) { cout << "Номеров пока нет.\n"; return; }
        for (const auto& room : rooms) room->printInfo();
    }

    void showBookings() const {
        cout << "\n--- Бронирования ---\n";
        if (bookings.empty()) { cout << "Бронирований пока нет.\n"; return; }
        for (const auto& booking : bookings) {
            cout << "Гость: " << booking.guestName
                 << " | номер: " << booking.roomNumber
                 << " | ночей: " << booking.days
                 << " | услуг: " << booking.services.size() << '\n';
        }
    }

    // Создаём бронирование после проверки введённых данных и доступности номера.
    void addBooking() {
        string guest;
        int roomNumber, days;
        cout << "Введите имя гостя: ";
        getline(cin, guest);
        cout << "Введите номер комнаты: ";
        if (!(cin >> roomNumber)) { inputError(); return; }
        cout << "Количество ночей: ";
        if (!(cin >> days) || days <= 0) { inputError(); return; }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        // Сначала проверяем, существует ли номер, и только затем меняем его состояние.
        Room* room = findRoom(roomNumber);
        if (!room) { cout << "Такого номера нет.\n"; return; }
        if (room->isOccupied()) { cout << "Номер уже занят.\n"; return; }

        bookings.emplace_back(guest, roomNumber, days);
        room->setOccupied(true);
        cout << "Бронирование добавлено.\n";
    }

    // Услуга добавляется к уже существующему бронированию по номеру комнаты.
    void addService() {
        int roomNumber;
        cout << "Введите номер комнаты для добавления услуги: ";
        if (!(cin >> roomNumber)) { inputError(); return; }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        Booking* booking = nullptr;
        for (auto& item : bookings)
            if (item.roomNumber == roomNumber) { booking = &item; break; }
        if (!booking) { cout << "Для этого номера нет бронирования.\n"; return; }

        cout << "1 — Завтрак (500 руб.)\n2 — Трансфер (1200 руб.)\n3 — Стирка (350 руб.)\nВыбор: ";
        int choice;
        if (!(cin >> choice)) { inputError(); return; }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        // Фабрика создаёт конкретную услугу; меню не зависит от её класса.
        auto service = ServiceFactory::createService(choice);
        if (!service) { cout << "Неизвестная услуга.\n"; return; }
        cout << "Добавлена услуга: " << service->getName() << '\n';
        booking->services.push_back(move(service));
    }

    // Формируем счёт: проживание по выбранной стратегии плюс все дополнительные услуги.
    void calculateBill() const {
        int roomNumber;
        cout << "Введите номер комнаты для расчёта: ";
        if (!(cin >> roomNumber)) { inputError(); return; }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        for (const auto& booking : bookings) {
            if (booking.roomNumber != roomNumber) continue;
            Room* room = findRoom(roomNumber);
            RegularPricing regular;
            LongStayPricing longStay;
            // Выбираем стратегию в зависимости от продолжительности проживания.
            const PricingStrategy* strategy = booking.days >= 7
                ? static_cast<const PricingStrategy*>(&longStay)
                : static_cast<const PricingStrategy*>(&regular);
            double accommodation = strategy->calculate(room->getPrice(), booking.days);
            cout << "\n--- Счёт ---\nГость: " << booking.guestName
                 << "\nНомер: " << roomNumber << " (" << room->getType() << ")"
                 << "\nНочей: " << booking.days
                 << "\nПроживание: " << fixed << setprecision(2) << accommodation << " руб.\n";
            cout << "Дополнительные услуги:\n";
            if (booking.services.empty()) cout << "Нет\n";
            for (const auto& service : booking.services)
                cout << "- " << service->getName() << ": " << service->getCost() << " руб.\n";
            cout << "Итого: " << accommodation + booking.servicesCost() << " руб.\n";
            return;
        }
        cout << "Бронирование не найдено.\n";
    }

    // Сохраняем сначала номера, затем бронирования и коды подключённых услуг.
    void save(const string& fileName) const {
        ofstream out(fileName);
        if (!out) { cout << "Не удалось сохранить файл.\n"; return; }
        out << rooms.size() << '\n';
        for (const auto& room : rooms) {
            int type = room->getType() == "Стандарт" ? 1 : 2;
            int detail = room->getDetail();
            out << type << '|' << room->getNumber() << '|' << room->getPrice()
                << '|' << detail << '|' << room->isOccupied() << '\n';
        }
        out << bookings.size() << '\n';
        for (const auto& booking : bookings) {
            out << booking.guestName << '|' << booking.roomNumber << '|'
                << booking.days << '|' << booking.services.size();
            for (const auto& service : booking.services) {
                int type = service->getName() == "Завтрак" ? 1 :
                           service->getName() == "Трансфер" ? 2 : 3;
                out << '|' << type;
            }
            out << '\n';
        }
        cout << "Данные сохранены в файл " << fileName << ".\n";
    }

    // При загрузке очищаем текущие данные и восстанавливаем объекты из файла.
    void load(const string& fileName) {
        ifstream in(fileName);
        if (!in) { cout << "Файл сохранения не найден.\n"; return; }
        rooms.clear();
        bookings.clear();
        size_t roomCount;
        if (!(in >> roomCount)) { cout << "Файл имеет неверный формат.\n"; return; }
        in.ignore(numeric_limits<streamsize>::max(), '\n');
        for (size_t i = 0; i < roomCount; ++i) {
            int type, number, detail, occupied;
            double price;
            char sep;
            if (!(in >> type >> sep >> number >> sep >> price >> sep >> detail >> sep >> occupied)) break;
            in.ignore(numeric_limits<streamsize>::max(), '\n');
            // Тип и дополнительные параметры позволяют фабрике восстановить нужный класс номера.
            auto room = RoomFactory::createRoom(type, number, price, detail);
            if (room) { room->setOccupied(occupied != 0); rooms.push_back(move(room)); }
        }
        size_t bookingCount;
        if (!(in >> bookingCount)) { cout << "Данные номеров загружены, бронирования отсутствуют.\n"; return; }
        in.ignore(numeric_limits<streamsize>::max(), '\n');
        for (size_t i = 0; i < bookingCount; ++i) {
            string line;
            if (!getline(in, line)) break;
            // Разбиваем строку бронирования по разделителю | на отдельные поля.
            vector<string> fields;
            size_t start = 0, pos;
            while ((pos = line.find('|', start)) != string::npos) {
                fields.push_back(line.substr(start, pos - start)); start = pos + 1;
            }
            fields.push_back(line.substr(start));
            if (fields.size() < 4) continue;
            Booking booking(fields[0], stoi(fields[1]), stoi(fields[2]));
            int count = stoi(fields[3]);
            for (int j = 0; j < count && 4 + j < static_cast<int>(fields.size()); ++j) {
                auto service = ServiceFactory::createService(stoi(fields[4 + j]));
                if (service) booking.services.push_back(move(service));
            }
            bookings.push_back(move(booking));
        }
        cout << "Данные загружены из файла " << fileName << ".\n";
    }

private:
    // Общая обработка ошибочного ввода: сбрасываем состояние потока и остаток строки.
    static void inputError() {
        cout << "Ошибка ввода. Операция отменена.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
};

int main() {
    setlocale(LC_ALL, "Russian");
    Hotel hotel;
    int choice; // Номер выбранного пользователем пункта меню.

    // Начальные номера для демонстрации работы программы.
    hotel.addRoom(RoomFactory::createRoom(1, 101, 2500, 2));
    hotel.addRoom(RoomFactory::createRoom(2, 201, 4200, 1));
    hotel.addRoom(RoomFactory::createRoom(1, 102, 2800, 2));

    // Цикл меню продолжается, пока пользователь не выберет пункт 0.
    do {
        cout << "\n===== СИСТЕМА УПРАВЛЕНИЯ ОТЕЛЕМ =====\n"
             << "1. Показать номера\n"
             << "2. Добавить номер\n"
             << "3. Забронировать номер\n"
             << "4. Показать бронирования\n"
             << "5. Добавить услугу к бронированию\n"
             << "6. Рассчитать стоимость проживания\n"
             << "7. Сохранить данные в файл\n"
             << "8. Загрузить данные из файла\n"
             << "0. Выход\nВыберите действие: ";
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Введите номер пункта меню.\n";
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        // Передаём выполнение нужному методу класса Hotel в зависимости от выбора.
        if (choice == 1) hotel.showRooms();
        else if (choice == 2) {
            int type, number, detail; double price;
            cout << "Тип: 1 — Стандарт, 2 — Люкс: ";
            if (!(cin >> type)) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); continue; }
            cout << "Номер комнаты: ";
            if (!(cin >> number)) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); continue; }
            cout << "Цена за ночь: ";
            if (!(cin >> price) || price <= 0) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); cout << "Некорректная цена.\n"; continue; }
            if (type == 1) { cout << "Количество кроватей: "; if (!(cin >> detail) || detail <= 0) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); continue; } }
            else if (type == 2) { cout << "Балкон есть? (1 — да, 0 — нет): "; if (!(cin >> detail) || (detail != 0 && detail != 1)) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); continue; } }
            else { cout << "Неизвестный тип номера.\n"; cin.ignore(numeric_limits<streamsize>::max(), '\n'); continue; }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            hotel.addRoom(RoomFactory::createRoom(type, number, price, detail));
        }
        else if (choice == 3) hotel.addBooking();
        else if (choice == 4) hotel.showBookings();
        else if (choice == 5) hotel.addService();
        else if (choice == 6) hotel.calculateBill();
        else if (choice == 7) hotel.save("hotel_data.txt");
        else if (choice == 8) hotel.load("hotel_data.txt");
        else if (choice != 0) cout << "Нет такого пункта меню.\n";
    } while (choice != 0);

    cout << "Работа программы завершена.\n";
    return 0;
}
