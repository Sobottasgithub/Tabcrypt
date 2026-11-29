cmake_minimum_required(VERSION 3.10)
project(tabcrypt)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}")

find_package(Sodium REQUIRED)

file(GLOB_RECURSE SOURCES "src/*.cpp" "src/*.c")
# file(GLOB_RECURSE HEADERS "include/*.h")

add_library(tabcrypt SHARED ${SOURCES})

target_include_directories(tabcrypt PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(tabcrypt PRIVATE tablog Sodium::Sodium)

install(TARGETS tabcrypt DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)
