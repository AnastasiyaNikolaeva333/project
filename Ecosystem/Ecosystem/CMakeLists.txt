cmake_minimum_required(VERSION 3.20)
project(Ecosystem VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Подключаем подпроекты
add_subdirectory(ecs)
add_subdirectory(simulation)
add_subdirectory(app)

# Тесты отключены в основной сборке (собираются отдельно через Visual Studio)
# option(BUILD_TESTS "Build automated tests" ON)
# if(BUILD_TESTS)
#     enable_testing()
#     add_subdirectory(tests)
# endif()