cmake_minimum_required(VERSION 3.16)
project(tech_prog LANGUAGES C CXX)

# Устанавливаем стандарт C++ (C++17)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Ищем библиотеку потоков (для работы SQLite)
find_package(Threads REQUIRED)

# Создаем библиотеку с логикой (база данных + интерфейс)
# сюда добавляем sqlite3.c
add_library(DatabaseCore
    src/app/console_database.cpp
    src/database/database.cpp
    sqlite3.c 
)

# Указываем, где искать заголовочные файлы (.hpp и sqlite3.h)
# CMAKE_CURRENT_SOURCE_DIR — это корневая папка проекта
target_include_directories(DatabaseCore PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/Include"
    "${CMAKE_CURRENT_SOURCE_DIR}" # Чтобы найти sqlite3.h, если он в корне
)

# Линкуем библиотеку потоков
target_link_libraries(DatabaseCore PUBLIC Threads::Threads)

# Создаем исполняемый файл (main.cpp)
add_executable(course_paper main.cpp)

# main зависит от DatabaseCore
target_link_libraries(course_paper PRIVATE DatabaseCore)

enable_testing()
# Автоматически скачиваем GoogleTest
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
FetchContent_MakeAvailable(googletest)

# Добавляем файл с тестами в сборку
add_executable(DatabaseTests tests/database_tests.cpp)
target_link_libraries(DatabaseTests PRIVATE DatabaseCore GTest::gtest_main)

# Подключаем автодискавери тестов
include(GoogleTest)
gtest_discover_tests(DatabaseTests)