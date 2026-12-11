#include <iostream>
#include <app/console_database.hpp>
#include <database/database.hpp>

int main()
{
    try
    {   //Инициализация базы данных (создаст файл shopping.db)
        auto &db = DataCore::Database::GetInstance("shopping.db");
        db.createSQLTable();

        //Создание инструментов интерфейса
        ConsoleIO console;
        CommandParser parser;
        DatabaseCommandHandler handler;

        console.writeLine("\033[32m\033[1mДобро пожаловать в приложение 'Список покупок'!\033[0m");
        console.writeLine("База данных загружена. Начинаем работу...");

        Command currentCmd = Command::Unknown;

        while (currentCmd != Command::Exit)
        {   // Читаем ввод -> Парсим в команду -> Выполняем
            currentCmd = parser.parse(console.readCommand());
            handler.execute(currentCmd, db, console);
        }
    }
    catch (const DataCore::ExceptDataBase &e)
    {   // Если база данных сломалась, выводим ошибку
        std::cerr << "\033[31m[Критическая ошибка БД]: \033[0m" << e.what() << std::endl;
        return 1;
    }
    catch (const std::exception& e)
    {
        // Ловим другие возможные ошибки (например, ошибки ввода)
        std::cerr << "\033[31m[Ошибка]: \033[0m" << e.what() << std::endl;
        return 1;
    }

    return 0;
}