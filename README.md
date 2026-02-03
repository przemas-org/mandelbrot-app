# Mandelbrot Set Rendering Application

A Linux desktop application that calculates Mandelbrot Set and renders its RGB pixel representation using OpenGL acceleration, supporting interactive zoom and pan operations with dynamic data refresh.

## Build Requirements

- CMake 3.15+
- Conan package manager
- Qt6 (Core, Widgets, OpenGLWidgets, OpenGL)
- C++17 compatible compiler
- OpenGL 3.3+ support

## Building the Project

### Install Dependencies and Configure

```bash
cd /home/przemas/proj/dynamic_axis_rendering
conan install . --build=missing --settings=build_type=Debug
cmake . --preset conan-debug
```

### Build

```bash
cd /home/przemas/proj/dynamic_axis_rendering/build/Debug
cmake --build .
```

### Run the Application

```bash
cd /home/przemas/proj/dynamic_axis_rendering/build/Debug
./mandelbrot_app
```

## Running Tests

After building, run all unit tests:

```bash
cd /home/przemas/proj/dynamic_axis_rendering/build/Debug
ctest --verbose
```

Or run individual test suites:

```bash
./tests/config_tests
./tests/pixel_buffer_tests
./tests/mock_data_provider_tests
./tests/coordinate_mapper_tests
./tests/viewport_state_tests
```

