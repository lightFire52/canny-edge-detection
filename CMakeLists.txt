cmake_minimum_required(VERSION 3.10)
project(canny_edge_detection)

set(CMAKE_CXX_STANDARD 20)

add_executable(canny_edge_detection src/main.cpp
        src/Camera.cpp
        src/Camera.h
        src/Canny.cpp
        src/Canny.h
        src/util.h
        src/Visualizer.cpp
        src/Visualizer.h
)
