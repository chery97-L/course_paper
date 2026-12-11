#pragma once

#include "sqlite3.h"
#include <optional> //для функции поиска товара: товар может быть найден, а может нет
#include <stdexcept>
#include <string>
#include <string_view> //не копирует текст в память, а просто «смотрит» на него. Экономия ресурсов при передаче имени товара в функцию

#include <database/product.hpp>

namespace DataCore
{

    class ExceptDataBase : public std::runtime_error
    {
    public:
        explicit ExceptDataBase(std::string_view message) : std::runtime_error(std::string(message)) {} //конструктор, при создании ошибки
    };

    //открытие и закрытие бд (RAII) 
    class SQLiteConnection
    {
    private:
        sqlite3 *_handle = nullptr;

    public:
        explicit SQLiteConnection(std::string_view fileName);
        ~SQLiteConnection();

        //запрет на копирование
        SQLiteConnection(const SQLiteConnection &) = delete;
        SQLiteConnection &operator=(const SQLiteConnection &) = delete;

        //оператор приведения типа
        operator sqlite3 *() const noexcept { return _handle; }
    };

    //Интерфейс. Контракт. «любая бд, ~ая хочет работать в этой программе, обязана уметь делать следующее..."
    //«Тот, кто унаследует этот интерфейс, ОБЯЗАН написать код для этой функции»
    class IDatabase
    {
    public:
        virtual ~IDatabase() = default;

        // Создать таблицу при запуске
        virtual void createSQLTable() = 0;
        // Добавить товар
        virtual long long addProduct(std::string_view name, int quantity) = 0;
        // Удалить товар
        virtual void deleteProduct(int id) = 0;
        // Удалить весь список
        virtual int clearProducts() = 0;
        // Отметить куплено/не куплено
        virtual void markAsBought(int id, bool isBought) = 0;
        // Показать весь список
        virtual void printAllProducts() = 0;
        // Найти товар по ID
        virtual std::optional<Product> getProductById(int id) = 0;
    };

    class Database : public IDatabase
    {
    private:
        SQLiteConnection DB;
        char *errorMessage = nullptr;

    protected: // доступно только внутри этого класса и его наследников
        explicit Database(std::string_view value = "shopping.db");

    public:
        ~Database() override = default; //override говорит компилятору: «Проверь, есть ли деструктор в родителе»

        Database(const Database &) = delete;
        Database &operator=(const Database &) = delete;

        static Database &GetInstance(std::string_view value = "shopping.db"); //static = эта ф-ия принадлежит самому классу, а не какому-то объекту. Её можно вызвать так: Database::GetInstance()

        void createSQLTable() override; //override — страховка
        long long addProduct(std::string_view name, int quantity) override;
        void deleteProduct(int id) override;
        int clearProducts() override;
        void markAsBought(int id, bool isBought) override;
        void printAllProducts() override;
        std::optional<Product> getProductById(int id) override;
    };
}

//Вот как мы храним данные(Product).
//
//Вот как мы управляем подключением(Connection).
//
//Вот что мы обязуемся делать(IDatabase).
//
//Вот класс, который это всё будет делать(Database).