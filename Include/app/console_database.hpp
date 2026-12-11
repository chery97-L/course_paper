#pragma once

#include <iostream>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility> //для функции std::forward
#include <vector>
#include <limits>
#include <type_traits>

#include <database/database.hpp>

enum class Command
{
    CreateTable = 1,
    Add,
    Delete,
    MarkBought,
    PrintProducts,
    GetProduct,
    ClearProducts,
    Exit = -1,
    Unknown = 100
};

class CommandParser
{
public:
    Command parse(std::string_view request) const;
};

class ConsoleIO
{
private:
    std::istream *_input;
    std::ostream *_output;

public:
    ConsoleIO(std::istream &input, std::ostream &output) noexcept;
    ConsoleIO() noexcept;

    std::string readCommand();
    void printInstruction();

    template <typename T>
    T readValue(std::string_view prompt, std::string_view errorMessage)
    {
        T value{};
        *_output << prompt;
        if constexpr (std::is_same_v<T, std::string>)
        {
            std::getline(*_input >> std::ws, value);
        }
        else {
            if (!(*_input >> value)) {
                throw std::ios_base::failure(std::string(errorMessage));
            }
            _input->ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        return value;
    }

    template <typename... Values>
    void write(Values &&...values) //rvalue reference = «передай мне данные максимально эффективно, без лишнего копирования»
    {
        ((*_output << std::forward<Values>(values)), ...);
    }

    template <typename... Values>
    void writeLine(Values &&...values)
    {
        write(std::forward<Values>(values)...);
        *_output << std::endl;
    }
};

class DatabaseCommandHandler
{
public:
    void execute(Command command, DataCore::IDatabase &database, ConsoleIO &console) const;
};
