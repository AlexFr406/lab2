#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <limits>
#include <algorithm>
#include <iomanip>
#include <cctype>
#include <clocale>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace std;

// ======================================================================
// ENUM — СТАТУС ЗАКАЗА
// Используется для обозначения состояния заказа.
// ======================================================================

enum class OrderStatus {
    New = 0,        // Новый заказ
    Completed,      // Завершен
    Canceled        // Отменён
};

// Преобразование enum → строка для вывода в меню
string orderStatusToString(OrderStatus s) {
    switch (s) {
    case OrderStatus::New:       return "Новый";
    case OrderStatus::Completed: return "Завершен";
    case OrderStatus::Canceled:  return "Отменен";
    default:                     return "Неизвестно";
    }
}

// ======================================================================
// КЛАСС Product — ТОВАР
// Хранит ID, название и цену товара.
// ======================================================================

class Product {
private:
    int id;             // Уникальный ID
    string name;        // Название товара
    double price;       // Цена товара

public:
    // Конструктор
    Product(int id_, const string& name_, double price_)
        : id(id_), name(name_), price(price_) {
    }

    // Геттеры
    int getId() const { return id; }
    const string& getName() const { return name; }
    double getPrice() const { return price; }
};

// ======================================================================
// OrderItem — ПОЗИЦИЯ ЗАКАЗА
// Содержит ID товара и количество.
// ======================================================================

class OrderItem {
private:
    int productId;      // ID товара
    int quantity;       // Количество купленных единиц

public:
    OrderItem(int productId_, int quantity_)
        : productId(productId_), quantity(quantity_) {
    }

    int getProductId() const { return productId; }
    int getQuantity() const { return quantity; }
};

// ======================================================================
// КЛАСС Order — ЗАКАЗ ПОКУПАТЕЛЯ
// Хранит фамилию, список позиций и статус.
// ======================================================================

class Order {
private:
    string surname;                 // Фамилия покупателя
    vector<OrderItem> items;        // Позиции заказа
    OrderStatus status;             // Статус заказа (enum)

public:
    Order(const string& surname_)
        : surname(surname_), status(OrderStatus::New) {
    }

    void addItem(const OrderItem& it) {
        items.push_back(it);
    }

    const string& getSurname() const { return surname; }
    const vector<OrderItem>& getItems() const { return items; }

    OrderStatus getStatus() const { return status; }
    void setStatus(OrderStatus s) { status = s; }

    // Подсчёт суммы заказа
    double calculateTotal(const vector<unique_ptr<Product>>& products) const {
        double total = 0.0;

        for (const auto& item : items) {
            int pid = item.getProductId();
            int qty = item.getQuantity();

            for (const auto& p : products) {
                if (p->getId() == pid) {
                    total += p->getPrice() * qty;
                    break;
                }
            }
        }
        return total;
    }
};

// ======================================================================
// INTERNETSHOP — ГЛАВНЫЙ КОНТЕЙНЕРНЫЙ КЛАСС (SINGLETON)
// Хранит ВСЕ товары и ВСЕ заказы.
// ======================================================================

class InternetShop {
private:
    vector<unique_ptr<Product>> products;     // Все товары
    vector<unique_ptr<Order>> orders;         // Все заказы
    int nextProductId;                        // Генератор ID товаров

    InternetShop() : nextProductId(1) {}

    InternetShop(const InternetShop&) = delete;

    InternetShop& operator=(const InternetShop&) = delete;

public:
    // (4) Единственный доступ к объекту
    static InternetShop& getInstance() {
        // (5) Единственный экземпляр — Meyers Singleton
        static InternetShop instance;
        return instance;
    }

    // Деструктор (требование лабораторной)
    ~InternetShop() {
        products.clear();
        orders.clear();
    }

    // Добавление товара
    int addProduct(const string& name, double price) {
        int id = nextProductId++;
        products.push_back(make_unique<Product>(id, name, price));
        return id;
    }

    const vector<unique_ptr<Product>>& getProducts() const {
        return products;
    }

    const Product* findProductById(int id) const {
        for (const auto& p : products)
            if (p->getId() == id) return p.get();
        return nullptr;
    }

    // Добавить заказ
    void addOrder(const Order& order) {
        orders.push_back(make_unique<Order>(order));
    }

    vector<unique_ptr<Order>>& getOrders() {
        return orders;
    }

    const vector<unique_ptr<Order>>& getOrders() const {
        return orders;
    }

    // Общая сумма всех заказов пользователя
    double getTotalForSurname(const string& surname) const {
        double total = 0;
        for (const auto& o : orders)
            if (o->getSurname() == surname)
                total += o->calculateTotal(products);
        return total;
    }
};

// ======================================================================
// ФУНКЦИИ ВВОДА (вне классов) — требование задания
// ======================================================================

// Удаляем пробелы
string trim(const string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

// Ввод непустой строки
string inputString(const string& prompt) {
    string s;
    while (true) {
        cout << prompt;
        getline(cin, s);
        s = trim(s);

        if (!s.empty()) return s;

        cout << "Ошибка: строка не может быть пустой!\n";
    }
}

// Проверка формата double
bool isValidPositiveDoubleString(const string& s) {
    bool hasDigit = false;
    bool hasDot = false;

    for (char ch : s) {
        if (isdigit((unsigned char)ch)) hasDigit = true;
        else if (ch == '.' && !hasDot) hasDot = true;
        else return false;
    }
    return hasDigit;
}

// Ввод цены с ограничением
double inputDouble(const string& prompt) {
    const double MAX_PRICE = 10000000.0;

    while (true) {
        cout << "(Цена: 1 ... 10 000 000)\n";
        string s = inputString(prompt);

        if (!isValidPositiveDoubleString(s)) {
            cout << "Ошибка: неверный формат числа.\n";
            continue;
        }

        double val = stod(s);
        if (val <= 0) {
            cout << "Ошибка: цена должна быть > 0.\n";
            continue;
        }
        if (val > MAX_PRICE) {
            cout << "Ошибка: цена не может быть больше 10 000 000.\n";
            continue;
        }
        return val;
    }
}

// Ввод положительного числа
bool isValidPositiveIntString(const string& s) {
    if (s.empty()) return false;
    for (char ch : s)
        if (!isdigit((unsigned char)ch)) return false;
    return true;
}

int inputInt(const string& prompt, int low, int high) {
    while (true) {
        string s = inputString(prompt);

        if (!isValidPositiveIntString(s)) {
            cout << "Ошибка: введите число!\n";
            continue;
        }

        int v = stoi(s);
        if (v < low || v > high) {
            cout << "Ошибка: число вне диапазона!\n";
            continue;
        }
        return v;
    }
}

// ======================================================================
// КОМАНДЫ МЕНЮ
// ======================================================================

void printProducts() {
    const auto& products = InternetShop::getInstance().getProducts();

    if (products.empty()) {
        cout << "Нет товаров.\n";
        return;
    }

    cout << "\nСписок товаров:\n";
    cout << left << setw(5) << "ID"
        << setw(20) << "Название"
        << setw(10) << "Цена\n";

    for (const auto& p : products) {
        cout << setw(5) << p->getId()
            << setw(20) << p->getName()
            << setw(10) << fixed << setprecision(2) << p->getPrice()
            << "\n";
    }
}

// Добавить товар
void cmdAddProduct() {
    string name = inputString("Название товара: ");
    double price = inputDouble("Цена товара: ");

    int id = InternetShop::getInstance().addProduct(name, price);
    cout << "Товар добавлен. ID = " << id << "\n";
}

// Создать заказ
void cmdCreateOrder() {
    InternetShop& shop = InternetShop::getInstance();

    if (shop.getProducts().empty()) {
        cout << "Нет товаров для заказа.\n";
        return;
    }

    string surname = inputString("Фамилия покупателя: ");
    Order order(surname);

    while (true) {
        printProducts();
        int pid = inputInt("ID товара (0 — закончить): ", 0, 1000000);

        if (pid == 0) break;

        const Product* p = shop.findProductById(pid);
        if (!p) {
            cout << "Товар не найден.\n";
            continue;
        }

        int qty = inputInt("Количество: ", 1, 10000);
        order.addItem(OrderItem(pid, qty));
    }

    if (order.getItems().empty()) {
        cout << "Заказ пуст.\n";
        return;
    }

    shop.addOrder(order);
    cout << "Заказ добавлен.\n";
}

// Показать заказанные товары по фамилии
void cmdShowOrdersBySurname() {
    const auto& shop = InternetShop::getInstance();
    string surname = inputString("Введите фамилию: ");

    bool found = false;

    for (const auto& o : shop.getOrders()) {
        if (o->getSurname() == surname) {
            found = true;
            cout << "\nЗаказ (" << orderStatusToString(o->getStatus()) << "):\n";

            for (const auto& item : o->getItems()) {
                const Product* p = shop.findProductById(item.getProductId());
                if (p) {
                    cout << p->getName()
                        << " x" << item.getQuantity()
                        << " = " << p->getPrice() * item.getQuantity() << "\n";
                }
            }
        }
    }

    if (!found) cout << "Нет заказов для этой фамилии.\n";
}

// Показать сумму заказа
void cmdShowTotalBySurname() {
    const auto& shop = InternetShop::getInstance();
    string surname = inputString("Введите фамилию: ");

    double total = shop.getTotalForSurname(surname);

    if (total == 0) {
        cout << "Нет заказов.\n";
        return;
    }

    cout << "Общая сумма: " << fixed << setprecision(2) << total << "\n";
}

// Изменить статус заказа
void cmdChangeOrderStatus() {
    InternetShop& shop = InternetShop::getInstance();
    string surname = inputString("Введите фамилию: ");

    Order* orderPtr = nullptr;

    for (auto& o : shop.getOrders()) {
        if (o->getSurname() == surname) {
            orderPtr = o.get();
            break;
        }
    }

    if (!orderPtr) {
        cout << "Нет заказов.\n";
        return;
    }

    cout << "Статус: " << orderStatusToString(orderPtr->getStatus()) << "\n";

    int s = inputInt("Новый статус (0-New, 1-Completed, 2-Canceled): ", 0, 2);
    orderPtr->setStatus((OrderStatus)s);

    cout << "Статус обновлен!\n";
}

// ======================================================================
// M A I N
// ======================================================================

void printMenu() {
    cout << "\n=== МЕНЮ ===\n";
    cout << "1. Добавить товар\n";
    cout << "2. Создать заказ\n";
    cout << "3. Показать товары клиента\n";
    cout << "4. Показать сумму заказа клиента\n";
    cout << "5. Изменить статус заказа\n";
    cout << "0. Выход\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
#endif

    setlocale(LC_ALL, "Russian");

    while (true) {
        printMenu();
        int cmd = inputInt("Выберите пункт: ", 0, 5);

        switch (cmd) {
        case 1: cmdAddProduct(); break;
        case 2: cmdCreateOrder(); break;
        case 3: cmdShowOrdersBySurname(); break;
        case 4: cmdShowTotalBySurname(); break;
        case 5: cmdChangeOrderStatus(); break;
        case 0:
            cout << "Выход...\n";
            return 0;
        }
    }
}
