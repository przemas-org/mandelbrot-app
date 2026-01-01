cmake_minimum_required(VERSION 3.15)
project(dynamic_axis CXX)

add_executable(${PROJECT_NAME} src/main.cpp)

find_package(Qt6 REQUIRED COMPONENTS OpenGLWidgets)
target_link_libraries(${PROJECT_NAME} PRIVATE Qt6::OpenGLWidgets)