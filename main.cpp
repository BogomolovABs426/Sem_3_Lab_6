#include <iostream>
#include <string>
#include <vector>
#include <libpq-fe.h>
#include <iomanip>

using namespace std;

class FurnitureStoreDB {
private:
    PGconn* connection; // указатель на соединение с БД, PGconn* - тип из libpq, хранит информацию о подключении
    
public:
    
    FurnitureStoreDB(const string& conninfo) {
        connection = PQconnectdb(conninfo.c_str());  
        if (PQstatus(connection) != CONNECTION_OK) { 
            cerr << "Connection to database failed: " << PQerrorMessage(connection) << endl;
            exit(1);  
        }
        cout << "Connected to database successfully!" << endl;
    }
    
    
    ~FurnitureStoreDB() {
        PQfinish(connection); 
    }
    // 1 метод Добавление нового клиента
    bool addClient(const string& firstName, const string& lastName, 
                   const string& email, const string& phone, 
                   const string& address) {
        
        string query = "INSERT INTO clients (first_name, last_name, email, phone, address) "
                      "VALUES ($1, $2, $3, $4, $5)";
        
        const char* params[5] = {
            firstName.c_str(),   
            lastName.c_str(),    
            email.c_str(),      
            phone.c_str(),      
            address.c_str()     
        };
        
        
        PGresult* res = PQexecParams(connection,  
                                     query.c_str(),  
                                     5,  
                                     NULL,  
                                     params,  
                                     NULL,  
                                     NULL,  
                                     0  
                                    );
        
        
	bool success = (PQresultStatus(res) == PGRES_COMMAND_OK);
        
        PQclear(res);
        return success;
    }
    
    // 2. Метод Поиск товаров по категории
    void searchProductsByCategory(int categoryId) {
        
        string query = 
            "SELECT p.product_id, p.product_name, p.price, p.stock_quantity, "
            "c.category_name "
            "FROM products p "  
            "JOIN categories c ON p.category_id = c.category_id "  
            "WHERE p.category_id = $1 AND p.stock_quantity > 0 "  
            "ORDER BY p.price";  
        
        
        string catIdStr = to_string(categoryId);
        
        const char* params[1] = {catIdStr.c_str()};
        
        
        PGresult* res = PQexecParams(connection, query.c_str(), 1, NULL, params, 
                                     NULL, NULL, 0);
        
        
        if (PQresultStatus(res) == PGRES_TUPLES_OK) {
            
            int rows = PQntuples(res);
            cout << "\nТовары в категории" << endl;
            for (int i = 0; i < rows; i++) {
                cout << "ID: " << PQgetvalue(res, i, 0)  
                     << ", Название: " << PQgetvalue(res, i, 1)  
                     << ", Цена: " << PQgetvalue(res, i, 2)  
                     << ", В наличии: " << PQgetvalue(res, i, 3)  
                     << ", Категория: " << PQgetvalue(res, i, 4)  
                     << endl;
            }
        } else {
            cout << "Нет товаров в данной категории." << endl;
        }
        PQclear(res);
    }
    
    // 3. Метод Создание нового заказа
    int createOrder(int clientId, const string& shippingAddress) {
        
        string query = 
            "INSERT INTO orders (client_id, shipping_address) "
            "VALUES ($1, $2) RETURNING order_id"; 
        
        
        string clientIdStr = to_string(clientId);
        
        const char* params[2] = {clientIdStr.c_str(), shippingAddress.c_str()};
        
        
        PGresult* res = PQexecParams(connection, query.c_str(), 2, NULL, params, 
                                     NULL, NULL, 0);
        
        
        int orderId = -1;
        
        if (PQresultStatus(res) == PGRES_TUPLES_OK && PQntuples(res) > 0) {
            
            orderId = atoi(PQgetvalue(res, 0, 0));  
            cout << "Заказ создан! Номер заказа: " << orderId << endl;
        } else {
            cout << "Ошибка при создании заказа." << endl;
            cout << "Возможно, клиент с ID " << clientId << " не существует." << endl;
        }
        PQclear(res);
        
        return orderId;
    }
    
    // 4. Метод Добавление товара в заказ
    bool addProductToOrder(int orderId, int productId, int quantity) {
        
        if (!checkStock(productId, quantity)) {
            cout << "Товара недостаточно на складе." << endl;
            return false;  
        }
        
        
        string priceQuery = "SELECT price FROM products WHERE product_id = $1";
        string prodIdStr = to_string(productId);
        const char* priceParams[1] = {prodIdStr.c_str()};
        
        
        PGresult* priceRes = PQexecParams(connection, priceQuery.c_str(), 1, NULL, 
                                          priceParams, NULL, NULL, 0);
        
        
        if (PQresultStatus(priceRes) != PGRES_TUPLES_OK || PQntuples(priceRes) == 0) {
            cout << "Товар с ID " << productId << " не найден." << endl;
            PQclear(priceRes);  
            return false;  
        }
        
        
        double unitPrice = atof(PQgetvalue(priceRes, 0, 0));  // atof - ASCII to float
        PQclear(priceRes);
        
        
        string query = 
            "INSERT INTO order_items (order_id, product_id, quantity, unit_price) "
            "VALUES ($1, $2, $3, $4)";
        
        
        string orderIdStr = to_string(orderId);
        string qtyStr = to_string(quantity);
        string priceStr = to_string(unitPrice);  
        
        
        const char* params[4] = {
            orderIdStr.c_str(),  
	    prodIdStr.c_str(),   
            qtyStr.c_str(),      
            priceStr.c_str()     
        };
        
        
        PGresult* res = PQexecParams(connection, query.c_str(), 4, NULL, params, 
                                     NULL, NULL, 0);
        
        
        bool success = (PQresultStatus(res) == PGRES_COMMAND_OK);
        
        if (success) {
            cout << "Товар добавлен в заказ!" << endl;
            
            updateOrderTotal(orderId);
            
            updateProductStock(productId, quantity);
        } else {
            cout << "Ошибка при добавлении товара в заказ." << endl;
            cout << "Возможно, заказ с ID " << orderId << " не существует." << endl;
        }
        PQclear(res);
        return success;
    }
    
    // 5. Метод: Обновление общей суммы заказа
    void updateOrderTotal(int orderId) {
        
        
        string query = 
            "UPDATE orders SET total_amount = "
            "(SELECT COALESCE(SUM(subtotal), 0) FROM order_items WHERE order_id = $1) "
            "WHERE order_id = $2";
        
        
        string orderIdStr = to_string(orderId);
        
        const char* params[2] = {orderIdStr.c_str(), orderIdStr.c_str()};
        
        
        PGresult* res = PQexecParams(connection, query.c_str(), 2, NULL, params, 
                                     NULL, NULL, 0);
        PQclear(res);
    }
    
    // 6. Метод: Обновление остатков товара
    void updateProductStock(int productId, int quantity) {
        
        string query = 
            "UPDATE products SET stock_quantity = stock_quantity - $1 "
            "WHERE product_id = $2";
        
        
        string prodIdStr = to_string(productId);
        string qtyStr = to_string(quantity);
        
        const char* params[2] = {qtyStr.c_str(), prodIdStr.c_str()};
        
        
        PGresult* res = PQexecParams(connection, query.c_str(), 2, NULL, params, 
                                     NULL, NULL, 0);
        PQclear(res);
    }
    
    // 7. Метод: Получение статистики продаж
    // 7. Метод: Получение статистики продаж
void getSalesStatistics() {
    // SQL запрос с несколькими JOIN и агрегатными функциями
    string query = 
        "SELECT "
        "c.category_name, "  // название категории
        "COUNT(DISTINCT oi.order_id) as orders_count, "  // количество уникальных заказов
        "SUM(oi.quantity) as total_quantity, "  // общее количество проданных товаров
        "SUM(oi.subtotal) as total_revenue, "   // общая выручка
        "AVG(oi.unit_price) as avg_price "      // средняя цена товаров в заказах
        "FROM order_items oi "  // основная таблица - позиции заказов
        "JOIN products p ON oi.product_id = p.product_id "  // соединяем с товарами
        "JOIN categories c ON p.category_id = c.category_id "  // соединяем с категориями
        "JOIN orders o ON oi.order_id = o.order_id "  // соединяем с заказами
        "WHERE o.status != 'cancelled' "  // исключаем отмененные заказы
        "GROUP BY c.category_name "  // группируем по категориям
        "HAVING SUM(oi.subtotal) > 0 "  // фильтруем группы с выручкой > 0
        "ORDER BY total_revenue DESC";  // сортируем по выручке (убывание)
    
    // Выполняем запрос (без параметров)
    PGresult* res = PQexec(connection, query.c_str());
    
    // Проверяем успешность выполнения
    if (PQresultStatus(res) == PGRES_TUPLES_OK) {
        int rows = PQntuples(res);  // количество строк результата
        if (rows > 0) {
            cout << "\nСтатистика продаж по категориям " << endl;
            // заголовки колонок с форматированием
            cout << left << setw(20) << "Категория"  // setw - ширина колонки
                 << setw(15) << "Заказов" 
                 << setw(15) << "Количество" 
                 << setw(15) << "Выручка" 
                 << setw(15) << "Ср. цена" << endl;
            // разделительная линия
            cout << string(80, '-') << endl;
            
            // выводим данные по строкам
            for (int i = 0; i < rows; i++) {
                // Преобразуем строковые значения в числа для форматирования
                double revenue = atof(PQgetvalue(res, i, 3));  // выручка
                double avgPrice = atof(PQgetvalue(res, i, 4));  // средняя цена
                
                cout << left << setw(20) << PQgetvalue(res, i, 0)  // категория
                     << setw(15) << PQgetvalue(res, i, 1)  // количество заказов
                     << setw(15) << PQgetvalue(res, i, 2)  // количество товаров
                     << setw(15) << fixed << setprecision(2) << revenue  // выручка с 2 знаками
                     << setw(15) << fixed << setprecision(2) << avgPrice << endl;  // средняя цена с 2 знаками
            }
        } else {
            cout << "\nНет данных для статистики." << endl;
        }
    } else {
        cout << "\nОшибка при получении статистики." << endl;
    }
    PQclear(res);
}
    
    // 8. Метод: Поиск клиентов с наибольшими заказами
    void getTopClients(int limit = 5) {
        
        string query = 
            "SELECT c.client_id, c.first_name, c.last_name, c.email, "
            "COUNT(o.order_id) as total_orders, "  
            "COALESCE(SUM(o.total_amount), 0) as total_spent "  
            "FROM clients c "  
            "LEFT JOIN orders o ON c.client_id = o.client_id "  
            "WHERE o.status != 'cancelled' OR o.order_id IS NULL "  
            "GROUP BY c.client_id "  
            "ORDER BY total_spent DESC "  
            "LIMIT $1";  
        
        
        string limitStr = to_string(limit);
        const char* params[1] = {limitStr.c_str()};
        
        
        PGresult* res = PQexecParams(connection, query.c_str(), 1, NULL, params, 
                                     NULL, NULL, 0);
        
        
        if (PQresultStatus(res) == PGRES_TUPLES_OK) {
            int rows = PQntuples(res);
            cout << "\nТоп клиентов" << endl;
            if (rows > 0) {
                
                for (int i = 0; i < rows; i++) {
                    cout << "ID: " << PQgetvalue(res, i, 0)  
                         << ", Имя: " << PQgetvalue(res, i, 1) << " " << PQgetvalue(res, i, 2)  
                         << ", Email: " << PQgetvalue(res, i, 3)  
                         << ", Заказов: " << PQgetvalue(res, i, 4)  
                         << ", Потрачено: " << PQgetvalue(res, i, 5)  
                         << endl;
                }
            } else {
                cout << "Нет данных о клиентах." << endl;
            }
        } else {
            cout << "\nОшибка при получении списка клиентов." << endl;
        }
        PQclear(res);
    }
    
    // 9. Метод: Обновление статуса заказа
    bool updateOrderStatus(int orderId, const string& status) {
        
        string query = "UPDATE orders SET status = $1 WHERE order_id = $2";
        
        
        string orderIdStr = to_string(orderId);
        const char* params[2] = {status.c_str(), orderIdStr.c_str()};
        
        
        PGresult* res = PQexecParams(connection, query.c_str(), 2, NULL, params, 
                                     NULL, NULL, 0);
        
	
        bool success = (PQresultStatus(res) == PGRES_COMMAND_OK);
        if (success) {
            cout << "Статус заказа обновлен!" << endl;
        } else {
            cout << "Ошибка при обновлении статуса." << endl;
            cout << "Возможно, заказ с ID " << orderId << " не существует." << endl;
        }
        PQclear(res);
        return success;
    }
    
    // 10. Метод: Получение деталей заказа
    void getOrderDetails(int orderId) {
        
        string query = 
            "SELECT o.order_id, o.order_date, o.status, o.total_amount, "
            "c.first_name, c.last_name, "  
            "p.product_name, oi.quantity, oi.unit_price, oi.subtotal "  
            "FROM orders o "  
            "JOIN clients c ON o.client_id = c.client_id "  
            "LEFT JOIN order_items oi ON o.order_id = oi.order_id "  
            "LEFT JOIN products p ON oi.product_id = p.product_id "  
            "WHERE o.order_id = $1 "  
            "ORDER BY p.product_name";  
        
        
        string orderIdStr = to_string(orderId);
        const char* params[1] = {orderIdStr.c_str()};
        
        
        PGresult* res = PQexecParams(connection, query.c_str(), 1, NULL, params, 
                                     NULL, NULL, 0);
        
        
        if (PQresultStatus(res) == PGRES_TUPLES_OK) {
            int rows = PQntuples(res);
            if (rows > 0) {
                cout << "\n Детали заказа #" << orderId << " ===" << endl;
                
                cout << "Клиент: " << PQgetvalue(res, 0, 4) << " " << PQgetvalue(res, 0, 5) << endl;
                cout << "Дата: " << PQgetvalue(res, 0, 1) << endl;
                cout << "Статус: " << PQgetvalue(res, 0, 2) << endl;
                cout << "Общая сумма: " << PQgetvalue(res, 0, 3) << endl;
                
                bool hasItems = false;  
                cout << "\nПозиции заказа:" << endl;
                
                
                for (int i = 0; i < rows; i++) {
                    
                    if (PQgetvalue(res, i, 6) != NULL) {
                        hasItems = true;  
                        
                        cout << "  - " << PQgetvalue(res, i, 6)  
                             << " x" << PQgetvalue(res, i, 7)    
                             << " по " << PQgetvalue(res, i, 8)  
                             << " = " << PQgetvalue(res, i, 9) << endl;  
                    }
                }
                if (!hasItems) {
                    cout << "  В заказе нет товаров." << endl;
                }
            } else {
                cout << "Заказ с ID " << orderId << " не найден." << endl;
            }
        } else {
            cout << "Ошибка при получении деталей заказа." << endl;
        }
        PQclear(res);
    }
    
    // 11. Метод: Проверка наличия товара на складе
    bool checkStock(int productId, int requestedQuantity) {
        
        string query = "SELECT stock_quantity FROM products WHERE product_id = $1";
        
        
        string prodIdStr = to_string(productId);
        const char* params[1] = {prodIdStr.c_str()};
        
        
        PGresult* res = PQexecParams(connection, query.c_str(), 1, NULL, params, 
                                     NULL, NULL, 0);
        
        bool available = false;  
        
        if (PQresultStatus(res) == PGRES_TUPLES_OK && PQntuples(res) > 0) {
            
            int stock = atoi(PQgetvalue(res, 0, 0));  
            
            available = (stock >= requestedQuantity);
        }
        PQclear(res);
        return available;
    }
    
    // 12. Метод: Поиск дубликатов email клиентов
    void findDuplicateEmails() {
        
        string query = 
            "SELECT email, COUNT(*) as duplicate_count "  
            "FROM clients "  
            "GROUP BY email "  
            "HAVING COUNT(*) > 1";  
        
        
        PGresult* res = PQexec(connection, query.c_str());
        
        
        if (PQresultStatus(res) == PGRES_TUPLES_OK) {
            int rows = PQntuples(res);
            if (rows > 0) {
                
                cout << "\n Найдены дубликаты email" << endl;
                for (int i = 0; i < rows; i++) {
                    cout << "Email: " << PQgetvalue(res, i, 0)  
                         << ", Дубликатов: " << PQgetvalue(res, i, 1) << endl;  
                }
            } else {
                cout << "\nДубликаты email не найдены." << endl;
            }
        } else {
            cout << "\nОшибка при поиске дубликатов email." << endl;
        }
        PQclear(res);
    }
    
    // 13. Метод: Показать всех клиентов
    void showAllClients() {
        
        string query = 
            "SELECT client_id, first_name, last_name, email, phone, address "
            "FROM clients ORDER BY client_id";  
        
        
	PGresult* res = PQexec(connection, query.c_str());
        
        
        if (PQresultStatus(res) == PGRES_TUPLES_OK) {
            int rows = PQntuples(res);
            cout << "\nСписок всех клиентов" << endl;
            
            cout << left << setw(5) << "ID" 
                 << setw(15) << "Имя" 
                 << setw(15) << "Фамилия" 
                 << setw(25) << "Email" 
                 << setw(15) << "Телефон" << endl;
            
            cout << string(75, '-') << endl;
            
            if (rows > 0) {
                
                for (int i = 0; i < rows; i++) {
                    cout << left << setw(5) << PQgetvalue(res, i, 0)  
                         << setw(15) << PQgetvalue(res, i, 1)  
                         << setw(15) << PQgetvalue(res, i, 2)  
                         << setw(25) << PQgetvalue(res, i, 3)  
                         << setw(15) << PQgetvalue(res, i, 4) << endl;  
                }
                cout << "\nВсего клиентов: " << rows << endl;
            } else {
                cout << "Нет зарегистрированных клиентов." << endl;
            }
        } else {
            cout << "\nОшибка при получении списка клиентов." << endl;
        }
        PQclear(res);
    }
};

void displayMenu() {
    cout << "\n=== Система управления магазином мебели ===" << endl;
    cout << "1. Добавить нового клиента" << endl;
    cout << "2. Поиск товаров по категории" << endl;
    cout << "3. Создать новый заказ" << endl;
    cout << "4. Добавить товар в заказ" << endl;
    cout << "5. Показать статистику продаж" << endl;
    cout << "6. Показать топ клиентов" << endl;
    cout << "7. Обновить статус заказа" << endl;
    cout << "8. Показать детали заказа" << endl;
    cout << "9. Проверить наличие товара" << endl;
    cout << "10. Найти дубликаты email" << endl;
    cout << "11. Показать всех клиентов" << endl;
    cout << "0. Выход" << endl;
    cout << "Выберите действие: ";
}

int main() {
    
    string conninfo = "host=localhost dbname=furniture_store user=postgres password=123456";
    FurnitureStoreDB db(conninfo);
    
    int choice;
    do {
        displayMenu();
        cin >> choice;
        cin.ignore(); 
        
        switch (choice) {
            case 1: {
                
                string firstName, lastName, email, phone, address;
                cout << "Имя: ";
                getline(cin, firstName);
                cout << "Фамилия: ";
                getline(cin, lastName);
                cout << "Email: ";
                getline(cin, email);
                cout << "Телефон: ";
                getline(cin, phone);
                cout << "Адрес: ";
                getline(cin, address);
                
                if (db.addClient(firstName, lastName, email, phone, address)) {
                    cout << "Клиент успешно добавлен!" << endl;
                } else {
                    cout << "Ошибка при добавлении клиента." << endl;
                    cout << "Возможно, клиент с таким email уже существует." << endl;
                }
                break;
            }
            
            case 2: {
                
                int categoryId;
                cout << "Введите ID категории (1-Диваны, 2-Кровати, 3-Столы, 4-Стулья, 5-Шкафы): ";
                cin >> categoryId;
                db.searchProductsByCategory(categoryId);
                break;
            }
            
            case 3: {
                
                int clientId;
                string address;
                
                
                cout << "\nСоздание нового заказа:" << endl;
                cout << "Для просмотра списка клиентов выберите пункт 11 в меню." << endl;
                cout << "ID клиента: ";
                cin >> clientId;
                cin.ignore();
                cout << "Адрес доставки: ";
                getline(cin, address);
                
                int orderId = db.createOrder(clientId, address);
                if (orderId != -1) {
                    
                }
                break;
            }
            
            case 4: {
                
                int orderId, productId, quantity;
                cout << "Номер заказа: ";
                cin >> orderId;
                cout << "ID товара (для просмотра товаров используйте пункт 2): ";
                cin >> productId;
                cout << "Количество: ";
                cin >> quantity;
                
                db.addProductToOrder(orderId, productId, quantity);
                break;
            }
            
            case 5:
                
                db.getSalesStatistics();
                break;
                
            case 6:
                
                db.getTopClients();
                break;
                
            case 7: {
                
                int orderId;
                string status;
                cout << "Номер заказа: ";
                cin >> orderId;
                cin.ignore();
                cout << "Новый статус (pending/processing/shipped/delivered/cancelled): ";
                getline(cin, status);
                
                db.updateOrderStatus(orderId, status);
                break;
            }
            
            case 8: {
                
                int orderId;
                cout << "Номер заказа: ";
                cin >> orderId;
                db.getOrderDetails(orderId);
                break;
            }
            
            case 9: {
                
                int productId, quantity;
                cout << "ID товара: ";
                cin >> productId;
                cout << "Необходимое количество: ";
                cin >> quantity;
                
                if (db.checkStock(productId, quantity)) {
                    cout << "Товар есть в наличии!" << endl;
                } else {
                    cout << "Товара недостаточно на складе." << endl;
                }
                break;
            }
            
            case 10:
                
                db.findDuplicateEmails();
                break;
                
            case 11:
                
                db.showAllClients();
                break;
                
            case 0:
                cout << "Выход из программы..." << endl;
                break;
                
            default:
                cout << "Неверный выбор. Попробуйте снова." << endl;
        }
        
        
        if (choice != 0) {
            cout << "\nНажмите Enter для продолжения...";
            cin.ignore();
        }
        
    } while (choice != 0);
    
    return 0;
}
