cmake_minimum_required(VERSION 3.15)
project(mandelbrot_app CXX)

# C++17 standard requirement
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable testing
option(BUILD_TESTING "Build tests" ON)
if(BUILD_TESTING)
    enable_testing()
    include(CTest)
endif()

# Qt automation for MOC, RCC, UIC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find Qt6 components
find_package(Qt6 6.2 REQUIRED COMPONENTS 
    Core 
    Widgets 
    OpenGLWidgets 
    OpenGL
)

# Create executable
add_executable(${PROJECT_NAME} 
    src/main.cpp
    src/config.cpp
    src/ui/main_window.cpp
    src/data/pixel_buffer.cpp
    src/data/mock_data_provider.cpp
    src/data/mandelbrot_data_provider.cpp
    src/data/data_refresh_manager.cpp
    src/data/data_worker.cpp
    src/rendering/viewport_renderer.cpp
    src/rendering/coordinate_mapper.cpp
    src/rendering/downsampler.cpp
    src/interaction/viewport_state.cpp
)

# Compiler flags
target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Debug>:-g -O0>
    $<$<CONFIG:Release>:-O3 -DNDEBUG>
)

option(USE_LOCAL_MANDELBROT_LIB "Use local mandelbrot library" OFF)

if (USE_LOCAL_MANDELBROT_LIB)
    add_subdirectory(
            /home/przemas/proj/mandelbrot/mandelbrot_set
            mandelbrot_set
    )
    target_link_libraries(${PROJECT_NAME} PUBLIC mandelbrot_set)
else()
    find_package(mandelbrot_set CONFIG REQUIRED)
    target_link_libraries(${PROJECT_NAME} PUBLIC mandelbrot_set::mandelbrot_set)
endif()

# Link Qt6 libraries
target_link_libraries(${PROJECT_NAME} PRIVATE 
    Qt6::Core
    Qt6::Widgets
    Qt6::OpenGLWidgets
    Qt6::OpenGL
)

# Add tests subdirectory
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
