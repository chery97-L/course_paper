cmake_minimum_required(VERSION 3.16)
project(tech_prog LANGUAGES C CXX)

# Устанавливаем стандарт C++ (C++17)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Ищем библиотеку потоков (для работы SQLite)
find_package(Threads REQUIRED)

# 1. Создаем библиотеку с логикой (база данных + интерфейс)
# сюда добавляем sqlite3.c
add_library(DatabaseCore
    src/app/console_database.cpp
    src/database/database.cpp
    sqlite3.c 
)

# 2. Указываем, где искать заголовочные файлы (.hpp и sqlite3.h)
# CMAKE_CURRENT_SOURCE_DIR — это корневая папка проекта
target_include_directories(DatabaseCore PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/Include"
    "${CMAKE_CURRENT_SOURCE_DIR}" # Чтобы найти sqlite3.h, если он в корне
)

# 3. Линкуем библиотеку потоков
target_link_libraries(DatabaseCore PUBLIC Threads::Threads)

# 4. Создаем исполняемый файл (ваш main.cpp)
add_executable(course_paper main.cpp)

# 5. Говорим, что наш main зависит от DatabaseCore
target_link_libraries(course_paper PRIVATE DatabaseCore)

# 6. (Опционально) Если база example.db есть в папке, скопируем её рядом с exe
# Если её нет, SQLite создаст новую при первом запуске
# configure_file(
#     "${CMAKE_CURRENT_SOURCE_DIR}/example.db"
#     "${CMAKE_CURRENT_BINARY_DIR}/shopping.db"
#     COPYONLY
# )