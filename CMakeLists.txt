cmake_minimum_required(VERSION 3.21)
project(OnlineStore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

add_executable(OnlineStore WIN32
    src/main.cpp
    src/Database.cpp
    src/LoginWindow.cpp
    src/StoreWindow.cpp
    src/AccountDialog.cpp
    src/CartDialog.cpp
    src/ProductDialog.cpp
    src/RegisterDialog.cpp
)

target_link_libraries(OnlineStore PRIVATE Qt6::Widgets Qt6::Sql)

# so the app can find config/app_config.json no matter where it's started from
target_compile_definitions(OnlineStore PRIVATE CONFIG_FILE="${CMAKE_SOURCE_DIR}/config/app_config.json")
