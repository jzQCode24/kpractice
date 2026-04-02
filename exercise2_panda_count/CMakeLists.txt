cmake_minimum_required(VERSION 3.10)

project(exercise2_panda_count)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_executable(
    exercise2_panda_count
    src/file_view.cpp
    src/main.cpp
    src/panda_counter.cpp
    src/system_info.cpp
)
target_include_directories(exercise2_panda_count PRIVATE include)
target_link_libraries(exercise2_panda_count PRIVATE Threads::Threads)
