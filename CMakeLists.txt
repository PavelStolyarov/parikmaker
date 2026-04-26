cmake_minimum_required(VERSION 3.16)
project(Barbershop CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Скачиваем nlohmann/json
include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp
    DOWNLOAD_NO_EXTRACT TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

add_executable(barbershop src/main.cpp)

target_link_libraries(barbershop PRIVATE wsock32 ws2_32)
target_include_directories(barbershop PRIVATE
    ${nlohmann_json_SOURCE_DIR}
)