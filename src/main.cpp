#include <QApplication>
#include <QMainWindow>
#include <QSurfaceFormat>
#include <QOpenGLContext>
#include <QOffscreenSurface>
#include "config.h"
#include "rendering/viewport_renderer.h"
#include "data/pixel_buffer.h"
#include "data/mock_data_provider.h"
#include <cstdlib>
#include <iostream>
#include <chrono>


int main(int argc, char *argv[]) {
    // Load and validate configuration
    AppConfig config = AppConfig::createDefault();
    std::string errorMessage;
    
    if (!config.validate(errorMessage)) {
        AppConfig::printErrorToStderr(errorMessage);
        return EXIT_FAILURE;
    }
    
    // Set required OpenGL format before creating QApplication
    // Request OpenGL 3.3 Core Profile
    QSurfaceFormat format;
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setDepthBufferSize(24);
    format.setStencilBufferSize(8);
    QSurfaceFormat::setDefaultFormat(format);
    
    QApplication app(argc, argv);
    
    // Test if OpenGL context can be created before creating the widget
    std::cout << "Testing OpenGL context creation..." << std::endl;
    QOffscreenSurface surface;
    surface.setFormat(format);
    surface.create();
    
    QOpenGLContext testContext;
    testContext.setFormat(format);
    if (!testContext.create()) {
        std::cerr << "Error: Failed to create OpenGL context." << std::endl;
        std::cerr << "This system may not support OpenGL 3.3 Core Profile." << std::endl;
        std::cerr << "\nTrying to detect available OpenGL version..." << std::endl;
        
        // Try with compatibility profile
        QSurfaceFormat compatFormat;
        compatFormat.setProfile(QSurfaceFormat::CompatibilityProfile);
        QOpenGLContext compatContext;
        compatContext.setFormat(compatFormat);
        if (compatContext.create()) {
            compatContext.makeCurrent(&surface);
            std::cerr << "System supports OpenGL " 
                      << compatContext.format().majorVersion() << "."
                      << compatContext.format().minorVersion();
            if (compatContext.format().profile() == QSurfaceFormat::CoreProfile) {
                std::cerr << " (Core Profile)" << std::endl;
            } else if (compatContext.format().profile() == QSurfaceFormat::CompatibilityProfile) {
                std::cerr << " (Compatibility Profile)" << std::endl;
            } else {
                std::cerr << " (No Profile)" << std::endl;
            }
            compatContext.doneCurrent();
        } else {
            std::cerr << "Could not detect OpenGL version." << std::endl;
        }
        
        std::cerr << "\nPossible solutions:" << std::endl;
        std::cerr << "1. Update your graphics drivers" << std::endl;
        std::cerr << "2. Check if your system supports OpenGL 3.3+" << std::endl;
        std::cerr << "3. Try running with: LIBGL_ALWAYS_SOFTWARE=1 ./dynamic_axis" << std::endl;
        return EXIT_FAILURE;
    }
    
    testContext.makeCurrent(&surface);
    std::cout << "OpenGL context created successfully:" << std::endl;
    std::cout << "  Version: " << testContext.format().majorVersion() 
              << "." << testContext.format().minorVersion() << std::endl;
    std::cout << "  Profile: ";
    if (testContext.format().profile() == QSurfaceFormat::CoreProfile) {
        std::cout << "Core" << std::endl;
    } else if (testContext.format().profile() == QSurfaceFormat::CompatibilityProfile) {
        std::cout << "Compatibility" << std::endl;
    } else {
        std::cout << "No Profile" << std::endl;
    }
    testContext.doneCurrent();
    
    // Create main window
    QMainWindow window;
    window.setWindowTitle("Dynamic Axis Rendering - DAR-12 Worker Thread");
    
    // Create MockDataProvider with simulated delay (100-300ms)
    MockDataProvider* dataProvider = new MockDataProvider(100, 300);
    
    // Create ViewportRenderer with error handling
    try {
        ViewportRenderer* renderer = new ViewportRenderer(&window, config, dataProvider);
        window.setCentralWidget(renderer);
        
        // Set fixed window size using configuration
        window.setFixedSize(config.viewportWidth, config.viewportHeight);
        window.show();
        
        std::cout << "\n=== DAR-12 Worker Thread Testing ===" << std::endl;
        std::cout << "Interactive testing enabled:" << std::endl;
        std::cout << "1. Use mouse wheel to zoom in/out" << std::endl;
        std::cout << "2. Click and drag to pan" << std::endl;
        std::cout << "3. Data will refresh automatically 1.5s after you stop interacting" << std::endl;
        std::cout << "4. UI should remain responsive during data generation" << std::endl;
        std::cout << "5. New interactions cancel pending data generation" << std::endl;
        std::cout << "=====================================\n" << std::endl;
        
        return app.exec();
    } catch (const std::exception& e) {
        // Handle OpenGL initialization failure
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
}
