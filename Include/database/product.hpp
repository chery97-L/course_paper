#pragma once

#include <string>

namespace DataCore
{

    struct Product
    {
        int id;
        std::string name;
        int quantity;
        bool is_bought;
    };
};