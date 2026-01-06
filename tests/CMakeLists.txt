# Find GTest package
find_package(GTest REQUIRED)

# Include GoogleTest module for test discovery
include(GoogleTest)

# Create test executable
add_executable(config_tests
    test_config.cpp
    ${CMAKE_SOURCE_DIR}/src/config.cpp
)

# Include directories
target_include_directories(config_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

# Link libraries
target_link_libraries(config_tests PRIVATE
    GTest::gtest
    GTest::gtest_main
    Qt6::Core
)

# Compiler flags for tests
target_compile_options(config_tests PRIVATE
    -Wall -Wextra -Wpedantic
)

# Discover tests
gtest_discover_tests(config_tests)

# Create pixel_buffer test executable
add_executable(pixel_buffer_tests
    test_pixel_buffer.cpp
    ${CMAKE_SOURCE_DIR}/src/data/pixel_buffer.cpp
)

# Include directories
target_include_directories(pixel_buffer_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

# Link libraries
target_link_libraries(pixel_buffer_tests PRIVATE
    GTest::gtest
    GTest::gtest_main
    Qt6::Core
)

# Compiler flags for tests
target_compile_options(pixel_buffer_tests PRIVATE
    -Wall -Wextra -Wpedantic
)

# Discover tests
gtest_discover_tests(pixel_buffer_tests)

# Create mock_data_provider test executable
add_executable(mock_data_provider_tests
    test_mock_data_provider.cpp
    ${CMAKE_SOURCE_DIR}/src/data/mock_data_provider.cpp
    ${CMAKE_SOURCE_DIR}/src/data/pixel_buffer.cpp
)

# Include directories
target_include_directories(mock_data_provider_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

# Link libraries
target_link_libraries(mock_data_provider_tests PRIVATE
    GTest::gtest
    GTest::gtest_main
    Qt6::Core
)

# Compiler flags for tests
target_compile_options(mock_data_provider_tests PRIVATE
    -Wall -Wextra -Wpedantic
)

# Discover tests
gtest_discover_tests(mock_data_provider_tests)

# Create coordinate_mapper test executable
add_executable(coordinate_mapper_tests
    test_coordinate_mapper.cpp
    ${CMAKE_SOURCE_DIR}/src/rendering/coordinate_mapper.cpp
)

# Include directories
target_include_directories(coordinate_mapper_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

# Link libraries
target_link_libraries(coordinate_mapper_tests PRIVATE
    GTest::gtest
    GTest::gtest_main
    Qt6::Core
)

# Compiler flags for tests
target_compile_options(coordinate_mapper_tests PRIVATE
    -Wall -Wextra -Wpedantic
)

# Discover tests
gtest_discover_tests(coordinate_mapper_tests)

# Create viewport_state test executable
add_executable(viewport_state_tests
    test_viewport_state.cpp
    ${CMAKE_SOURCE_DIR}/src/interaction/viewport_state.cpp
    ${CMAKE_SOURCE_DIR}/src/config.cpp
)

# Include directories
target_include_directories(viewport_state_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

# Link libraries (including pthread for thread safety tests)
target_link_libraries(viewport_state_tests PRIVATE
    GTest::gtest
    GTest::gtest_main
    Qt6::Core
    pthread
)

# Compiler flags for tests
target_compile_options(viewport_state_tests PRIVATE
    -Wall -Wextra -Wpedantic
)

# Discover tests
gtest_discover_tests(viewport_state_tests)

# Create zoom_interaction test executable
add_executable(zoom_interaction_tests
    test_zoom_interaction.cpp
    ${CMAKE_SOURCE_DIR}/src/interaction/viewport_state.cpp
    ${CMAKE_SOURCE_DIR}/src/rendering/coordinate_mapper.cpp
    ${CMAKE_SOURCE_DIR}/src/config.cpp
)

# Include directories
target_include_directories(zoom_interaction_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

# Link libraries (including Qt Widgets for QApplication and OpenGL for ViewportRenderer)
target_link_libraries(zoom_interaction_tests PRIVATE
    GTest::gtest
    GTest::gtest_main
    Qt6::Core
    Qt6::Widgets
    Qt6::OpenGLWidgets
    Qt6::OpenGL
)

# Compiler flags for tests
target_compile_options(zoom_interaction_tests PRIVATE
    -Wall -Wextra -Wpedantic
)

# Discover tests
gtest_discover_tests(zoom_interaction_tests)

# Create pan_interaction test executable
add_executable(pan_interaction_tests
    test_pan_interaction.cpp
    ${CMAKE_SOURCE_DIR}/src/interaction/viewport_state.cpp
    ${CMAKE_SOURCE_DIR}/src/rendering/coordinate_mapper.cpp
    ${CMAKE_SOURCE_DIR}/src/config.cpp
)

# Include directories
target_include_directories(pan_interaction_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

# Link libraries
target_link_libraries(pan_interaction_tests PRIVATE
    GTest::gtest
    GTest::gtest_main
    Qt6::Core
    Qt6::Widgets
    Qt6::OpenGLWidgets
    Qt6::OpenGL
)

# Compiler flags for tests
target_compile_options(pan_interaction_tests PRIVATE
    -Wall -Wextra -Wpedantic
)

# Discover tests
gtest_discover_tests(pan_interaction_tests)

# Create data_refresh_manager test executable
add_executable(data_refresh_manager_tests
    test_data_refresh_manager.cpp
    ${CMAKE_SOURCE_DIR}/src/data/data_refresh_manager.cpp
    ${CMAKE_SOURCE_DIR}/src/interaction/viewport_state.cpp
    ${CMAKE_SOURCE_DIR}/src/config.cpp
)

# Include directories
target_include_directories(data_refresh_manager_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

# Link libraries
target_link_libraries(data_refresh_manager_tests PRIVATE
    GTest::gtest
    GTest::gtest_main
    Qt6::Core
    Qt6::Widgets
)

# Compiler flags for tests
target_compile_options(data_refresh_manager_tests PRIVATE
    -Wall -Wextra -Wpedantic
)

# Discover tests
gtest_discover_tests(data_refresh_manager_tests)

# Create data_worker test executable
add_executable(data_worker_tests
    test_data_worker.cpp
    ${CMAKE_SOURCE_DIR}/src/data/data_worker.cpp
    ${CMAKE_SOURCE_DIR}/src/data/mock_data_provider.cpp
    ${CMAKE_SOURCE_DIR}/src/data/pixel_buffer.cpp
    ${CMAKE_SOURCE_DIR}/src/rendering/downsampler.cpp
    ${CMAKE_SOURCE_DIR}/src/config.cpp
)

# Include directories
target_include_directories(data_worker_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

# Link libraries (including pthread for threading)
target_link_libraries(data_worker_tests PRIVATE
    GTest::gtest
    GTest::gtest_main
    Qt6::Core
    Qt6::Widgets
    pthread
)

# Compiler flags for tests
target_compile_options(data_worker_tests PRIVATE
    -Wall -Wextra -Wpedantic
)

# Discover tests
gtest_discover_tests(data_worker_tests)

