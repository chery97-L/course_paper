#include <gtest/gtest.h>

#include <sstream>
#include <string>
#include <string_view>

#include <app/console_database.hpp>
#include <database/database.hpp>

namespace
{
    // Функция возвращает подключение к базе данных в оперативной памяти (":memory:").
    // Это означает, что тесты не создают файлов на диске и не портят реальную базу shopping.db.
    DataCore::IDatabase& database()
    {
        static DataCore::IDatabase& instance = DataCore::Database::GetInstance(":memory:");
        return instance;
    }

    // Класс-фикстура для тестов
    class DatabaseTests : public ::testing::Test
    {
    protected:
        // SetUpTestSuite вызывается ОДИН раз перед запуском всех тестов в этом блоке
        static void SetUpTestSuite()
        {
            database().createSQLTable(); // Создание таблицы (убедитесь, что у вас в коде нет опечатки Tabble)
        }
    };

    // Тест 1: Добавление и получение товара
    TEST_F(DatabaseTests, AddsAndRetrievesProduct)
    {
        constexpr std::string_view name = "gtest_add_product";
        constexpr int quantity = 5;

        const long long id = database().addProduct(name, quantity);

        ASSERT_GT(id, 0); // Проверка, что ID больше нуля
        const auto product = database().getProductById(static_cast<int>(id));

        ASSERT_TRUE(product.has_value()); // Проверка, что товар найден
        EXPECT_EQ(product->name, name);   // Проверка имени
        EXPECT_EQ(product->quantity, quantity); // Проверка количества
        EXPECT_FALSE(product->is_bought); // По умолчанию товар не куплен
    }

    // Тест 2: Обновление статуса товара (куплено/не куплено)
    TEST_F(DatabaseTests, UpdatesProductStatus)
    {
        constexpr std::string_view name = "gtest_status_update";
        const long long id = database().addProduct(name, 1);

        ASSERT_GT(id, 0);
        database().markAsBought(static_cast<int>(id), true);

        const auto product = database().getProductById(static_cast<int>(id));
        ASSERT_TRUE(product.has_value());
        EXPECT_TRUE(product->is_bought); // Проверка, что статус изменился на "куплено"
    }

    // Тест 3: Удаление товара
    TEST_F(DatabaseTests, DeletesProduct)
    {
        constexpr std::string_view name = "gtest_delete_product";
        const long long id = database().addProduct(name, 2);

        ASSERT_GT(id, 0);
        database().deleteProduct(static_cast<int>(id));

        // Проверяем, что после удаления товар не находится
        EXPECT_FALSE(database().getProductById(static_cast<int>(id)).has_value());
    }

    // Тест 4: Проверка парсера команд (без учета регистра)
    TEST_F(DatabaseTests, ParsesCommandsCaseInsensitively)
    {
        const CommandParser parser;

        EXPECT_EQ(parser.parse("add"), Command::Add);
        EXPECT_EQ(parser.parse("ADD"), Command::Add);
        EXPECT_EQ(parser.parse("2"), Command::Add);
        EXPECT_EQ(parser.parse("printproducts"), Command::PrintProducts);
        EXPECT_EQ(parser.parse("not-a-command"), Command::Unknown);
    }

    // Тест 5: Проверка внедрения потоков ввода/вывода в консоль
    TEST_F(DatabaseTests, ConsoleInputCanBeInjected)
    {
        // Имитируем ввод пользователя (как будто он написал "ADD")
        std::istringstream input("ADD");
        std::ostringstream output;

        ConsoleIO console(input, output);

        EXPECT_EQ(console.readCommand(), "ADD");

        // Проверяем, что в поток вывода попал текст с приглашением ко вводу
        EXPECT_NE(output.str().find("Введите команду"), std::string::npos);
    }

} // namespace