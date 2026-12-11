#include <database/database.hpp>

#include <iostream>
#include <string>
#include <utility>

// Конструктор подключения
DataCore::SQLiteConnection::SQLiteConnection(std::string_view fileName)
{
    const std::string path(fileName);
    const int rc = sqlite3_open(path.c_str(), &_handle);
    if (rc != SQLITE_OK)
    {
        const std::string errorMessage = "Error opening database: " + path +
                                         " | Error: " + (_handle ? sqlite3_errmsg(_handle) : "unknown SQLite error");
        if (_handle)
            sqlite3_close_v2(_handle);
        _handle = nullptr;
        throw ExceptDataBase(errorMessage);
    }
}

// Деструктор подключения
DataCore::SQLiteConnection::~SQLiteConnection()
{
    if (_handle)
        sqlite3_close_v2(_handle);
}

// Конструктор базы данных
DataCore::Database::Database(std::string_view value) : DB(value)
{
}

// Получение единственного экземпляра (Синглтон)
DataCore::Database &DataCore::Database::GetInstance(std::string_view value)
{
    // Статический объект создается один раз при первом вызове
    static Database instance(value);
    return instance;
}

void DataCore::Database::createSQLTable()
{
    std::string sql = "CREATE TABLE IF NOT EXISTS PRODUCTS("
                      "ID INTEGER PRIMARY KEY AUTOINCREMENT, "
                      "NAME TEXT NOT NULL, "
                      "QUANTITY INT NOT NULL,"
                      "IS_BOUGHT INTEGER DEFAULT 0);";
    // Выполнение запроса
    int exit = sqlite3_exec(DB, sql.c_str(), NULL, 0, &errorMessage);
    if (exit != SQLITE_OK)
    {
        std::string errorMsg = "Error create SQL Tabble: " + std::string(errorMessage);
        sqlite3_free(errorMessage);
        throw ExceptDataBase(errorMsg);
    }
    else
    {
        std::cout << "The table has been created or already exists." << std::endl;
    }
}

// Добавление товара
long long DataCore::Database::addProduct(std::string_view name, int quantity)
{
    const char* sql = "INSERT INTO PRODUCTS (NAME, QUANTITY) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(DB, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        throw ExceptDataBase(
            std::string("Couldn't prepare the product addition: ") +
            sqlite3_errmsg(DB));
    }

    int result = sqlite3_bind_text(
        stmt, 1, name.empty() ? "" : name.data(),
        static_cast<int>(name.size()), SQLITE_TRANSIENT);

    if (result == SQLITE_OK)
    {
        result = sqlite3_bind_int(stmt, 2, quantity);
    }

    if (result == SQLITE_OK)
    {
        result = sqlite3_step(stmt);
    }

    if (result != SQLITE_DONE)
    {
        const std::string error = sqlite3_errmsg(DB);
        sqlite3_finalize(stmt);
        throw ExceptDataBase("Couldn't add the product: " + error);
    }

    const long long newId = sqlite3_last_insert_rowid(DB);
    sqlite3_finalize(stmt);
    return newId;
}

//Удаление списка покупок
int DataCore::Database::clearProducts() {
    if (sqlite3_exec(DB, "DELETE FROM PRODUCTS;", nullptr, nullptr, nullptr) != SQLITE_OK) {
        throw ExceptDataBase(std::string("Couldn't delete list of products: ") +
            sqlite3_errmsg(DB));
    }
    return sqlite3_changes(DB);
}

//Удаление товара
void DataCore::Database::deleteProduct(int id)
{
    sqlite3_stmt *stmt;
    std::string sql = "DELETE FROM PRODUCTS WHERE ID = ?;";

    if (sqlite3_prepare_v2(DB, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK)
    {
        sqlite3_bind_int(stmt, 1, id);

        if (sqlite3_step(stmt) == SQLITE_DONE)
        {
            // sqlite3_changes возвращает количество измененных строк
            if (sqlite3_changes(DB) > 0)
            {
                std::cout << "[Success] Product with ID " << id << " deleted." << std::endl;
            }
            else
            {
                std::cout << "[Warning] Product with ID " << id << " not found." << std::endl;
            }
        }
        sqlite3_finalize(stmt);
    }
}

//Отметить товар как купленный / не купленный
void DataCore::Database::markAsBought(int id, bool isBought)
{
    sqlite3_stmt *stmt;
    // Обновляем статус IS_BOUGHT (0 или 1) для конкретного ID
    std::string sql = "UPDATE PRODUCTS SET IS_BOUGHT = ? WHERE ID = ?;";

    if (sqlite3_prepare_v2(DB, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK)
    {
        // Привязываем параметры по порядку знаков '?'
        sqlite3_bind_int(stmt, 1, isBought ? 1 : 0);
        sqlite3_bind_int(stmt, 2, id);

        if (sqlite3_step(stmt) == SQLITE_DONE)
        {
            if (sqlite3_changes(DB) > 0)
            {
                std::cout << "[Success] Product status updated." << std::endl;
            }
            else
            {
                std::cout << "[Warning] Product with ID " << id << " not found." << std::endl;
            }
        }
        sqlite3_finalize(stmt);
    }
}

//Показать весь список покупок
void DataCore::Database::printAllProducts()
{
    sqlite3_stmt *stmt;
    std::string selectQuery = "SELECT ID, NAME, QUANTITY, IS_BOUGHT FROM PRODUCTS;";
    sqlite3_prepare_v2(DB, selectQuery.c_str(), -1, &stmt, NULL);

    std::cout << "\n Shopping list: " << std::endl;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        const unsigned char* name = sqlite3_column_text(stmt, 1);
        int quantity = sqlite3_column_int(stmt, 2);
        int isBoughtInt = sqlite3_column_int(stmt, 3);

        std::string status = (isBoughtInt == 1) ? "[V] Bought" : "[ ] Need to buy";
        std::cout << "ID: " << id
                  << " | " << status
                  << " | " << (name ? reinterpret_cast<const char*>(name) : "Unknown")
                  << " (Quantity: " << quantity << ")" << std::endl;
    }
    sqlite3_finalize(stmt);
}

//Найти один товар по ID (возвращает структуру Product)
std::optional<DataCore::Product> DataCore::Database::getProductById(int id)
{
    sqlite3_stmt* stmt = nullptr;
    std::string sql = "SELECT ID, NAME, QUANTITY, IS_BOUGHT FROM PRODUCTS WHERE ID = ?;";
    std::optional<Product> result = std::nullopt;

    if (sqlite3_prepare_v2(DB, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, id);

        if (sqlite3_step(stmt) == SQLITE_ROW) {
            Product p;
            p.id = sqlite3_column_int(stmt, 0);
            const unsigned char* namePtr = sqlite3_column_text(stmt, 1);
            p.name = namePtr ? reinterpret_cast<const char*>(namePtr) : "Unknown";
            p.quantity = sqlite3_column_int(stmt, 2);
            p.is_bought = (sqlite3_column_int(stmt, 3) == 1);

            result = p;
        }
    }
    if (stmt) {
        sqlite3_finalize(stmt);
    }
    return result;
}
