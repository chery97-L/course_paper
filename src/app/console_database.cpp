#include <algorithm> // std::tolower
#include <cctype>    // для std::tolower
#include <iostream>
#include <string>
#include <unordered_map>

#include <app/console_database.hpp>

//анонимное пространство имен
namespace
{
    // Insensitive Equals (Сравнение без учета регистра)
    bool iequals(std::string_view str1, std::string_view str2)
    {
        // 1. Если длины разные, строки точно не равны
        if (str1.size() != str2.size())
            return false;

        // 2. Сравниваем посимвольно
        for (size_t i = 0; i < str1.size(); ++i)
        {
            if (std::tolower(static_cast<unsigned char>(str1[i])) !=
                std::tolower(static_cast<unsigned char>(str2[i])))
                return false;
        }
        return true;
    }

    const std::unordered_map<std::string, Command> commandMap = {
        {"createtable", Command::CreateTable}, {"1", Command::CreateTable},
        {"add", Command::Add},                 {"2", Command::Add},
        {"delete", Command::Delete},           {"3", Command::Delete},
        {"markbought", Command::MarkBought},   {"4", Command::MarkBought},
        {"printproducts", Command::PrintProducts}, {"5", Command::PrintProducts},
        {"getproduct", Command::GetProduct},   {"6", Command::GetProduct},
        {"clearproducts", Command::ClearProducts}, {"7", Command::ClearProducts},
        {"exit", Command::Exit},               {"-1", Command::Exit}
    };
} // namespace

Command CommandParser::parse(std::string_view request) const
{
    const auto it = commandMap.find(std::string(request));
    if (it != commandMap.end())
        return it->second;

    for (const auto& [key, command] : commandMap)
    {
        if (iequals(request, key))
            return command;
    }

    return Command::Unknown;
}

ConsoleIO::ConsoleIO(std::istream& input, std::ostream& output) noexcept
    : _input(&input), _output(&output)
{
}

ConsoleIO::ConsoleIO() noexcept : ConsoleIO(std::cin, std::cout)
{
}

std::string ConsoleIO::readCommand()
{
    printInstruction();
    return readValue<std::string>("\033[32m\033[1mВведите команду: \033[0m",
        "Ошибка ввода команды");
}

void ConsoleIO::printInstruction()
{
    writeLine("\033[32m**********************************************************\033[0m");
    writeLine("1.) \033[31m\"createtable\"\033[0m или \033[31m\"1\"\033[0m - Создать таблицу");
    writeLine("2.) \033[31m\"add\"\033[0m         или \033[31m\"2\"\033[0m - Добавить товар");
    writeLine("3.) \033[31m\"delete\"\033[0m      или \033[31m\"3\"\033[0m - Удалить товар по ID");
    writeLine("4.) \033[31m\"markbought\"\033[0m  или \033[31m\"4\"\033[0m - Отметить куплено/не куплено");
    writeLine("5.) \033[31m\"printproducts\"\033[0m или \033[31m\"5\"\033[0m - Показать весь список");
    writeLine("6.) \033[31m\"getproduct\"\033[0m  или \033[31m\"6\"\033[0m - Найти товар по ID");
    writeLine("7.) \033[31m\"clearproducts\"\033[0m  или \033[31m\"7\"\033[0m - Очистить список покупок");
    writeLine("-1.) \033[31m\"exit\"\033[0m       или \033[31m\"-1\"\033[0m - Выйти из программы");
    writeLine("\033[32m**********************************************************\033[0m");
}

void DatabaseCommandHandler::execute(Command command, DataCore::IDatabase& db, ConsoleIO& console) const
{
    switch (command)
    {
    case Command::CreateTable:
        db.createSQLTable(); // Обратите внимание: с двумя 'b' (как в вашем .hpp)
        break;

    case Command::Add:
    {
        const auto name = console.readValue<std::string>("Введите название товара: ", "Ошибка ввода названия");
        const auto quantity = console.readValue<int>("Введите количество: ", "Ошибка ввода количества");
        const long long newId = db.addProduct(name, quantity);
        console.writeLine("\033[32m[Успех] Товар добавлен. ID: \033[0m", newId);
        break;
    }

    case Command::Delete: // <--- ВОТ ОН, ВОССТАНОВЛЕННЫЙ БЛОК
    {
        const int id = console.readValue<int>("Введите ID товара для удаления: ", "Ошибка ввода ID");
        db.deleteProduct(id);
        break;
    }

    case Command::MarkBought:
    {
        const int id = console.readValue<int>("Введите ID товара: ", "Ошибка ввода ID");
        const int status = console.readValue<int>("Введите статус (1 - куплено, 0 - не куплено): ", "Ошибка ввода статуса");

        db.markAsBought(id, status == 1);
        break;
    }

    case Command::PrintProducts:
        db.printAllProducts();
        break;

    case Command::GetProduct:
    {
        const int id = console.readValue<int>("Введите ID товара для поиска: ", "Ошибка ввода ID");
        const auto product = db.getProductById(id);

        if (product.has_value())
        {
            std::string status = product->is_bought ? "Куплено" : "Не куплено";
            console.writeLine("[Найдено] ID: ", product->id,
                " | Название: ", product->name,
                " | Кол-во: ", product->quantity,
                " | Статус: ", status);
        }
        else
        {
            console.writeLine("\033[31m[Ошибка] Товар с ID \033[0m", id, " не найден.");
        }
        break;
    }

    case Command::ClearProducts:
    {
        const auto answer = console.readValue<std::string>(
            "Удалить все товары? Введите yes для подтверждения: ", "");

        if (answer != "yes") {
            console.writeLine("Очистка отменена.");
            break;
        }

        const int removed = db.clearProducts();
        console.writeLine("Удалено товаров: ", removed);
        break;
    }

    case Command::Exit:
        console.writeLine("Выход из программы...");
        break;

    default:
        console.writeLine("\033[31mКоманда не распознана.\033[0m");
        break;
    }
}