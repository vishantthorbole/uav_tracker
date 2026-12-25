cmake_minimum_required(VERSION 3.16)
project(uav_tracker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ENABLE_SANITIZERS "Enable ASan and UBSan" OFF)

find_package(OpenCV REQUIRED)
find_package(Threads REQUIRED)

# Reusable vision library
add_library(uav_vision src/tracker.cpp)
target_include_directories(uav_vision PUBLIC include)
target_link_libraries(uav_vision PUBLIC ${OpenCV_LIBS})
target_compile_options(uav_vision PRIVATE -Wall -Wextra -Wpedantic)

# Main application
add_executable(uav_tracker
    src/main.cpp
    src/camera.cpp
)

target_link_libraries(uav_tracker PRIVATE
    uav_vision
    Threads::Threads
)
target_compile_options(uav_tracker PRIVATE -Wall -Wextra -Wpedantic)

if(ENABLE_SANITIZERS)
    target_compile_options(uav_vision PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_compile_options(uav_tracker PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(uav_tracker PRIVATE -fsanitize=address,undefined)
endif()