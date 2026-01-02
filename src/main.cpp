#include <QApplication>
#include <QMainWindow>
#include <QSurfaceFormat>
#include <QOpenGLContext>
#include <QOffscreenSurface>
#include <QTimer>
#include "config.h"
#include "rendering/viewport_renderer.h"
#include "data/pixel_buffer.h"
#include <cstdlib>
#include <iostream>
#include <chrono>

// Helper function to create a test pattern (checkerboard)
PixelBuffer createTestPattern(int width, int height) {
    std::vector<uint8_t> data(width * height * 3);
    
    int squareSize = 32;  // Size of each checkerboard square
    
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int idx = (y * width + x) * 3;
            
            // Checkerboard pattern
            bool isWhite = ((x / squareSize) + (y / squareSize)) % 2 == 0;
            
            if (isWhite) {
                // White square with colored gradient
                data[idx + 0] = 200 + (x * 55 / width);      // R
                data[idx + 1] = 200 + (y * 55 / height);     // G
                data[idx + 2] = 255;                         // B
            } else {
                // Dark square
                data[idx + 0] = 40;  // R
                data[idx + 1] = 40;  // G
                data[idx + 2] = 80;  // B
            }
        }
    }
    
    return PixelBuffer(width, height, std::move(data));
}

// Helper function to create a gradient test pattern
PixelBuffer createGradientPattern(int width, int height) {
    std::vector<uint8_t> data(width * height * 3);
    
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int idx = (y * width + x) * 3;
            
            // RGB gradient
            data[idx + 0] = static_cast<uint8_t>(255 * x / width);       // R gradient left-to-right
            data[idx + 1] = static_cast<uint8_t>(255 * y / height);      // G gradient top-to-bottom
            data[idx + 2] = static_cast<uint8_t>(128 + 127 * x / width); // B gradient
        }
    }
    
    return PixelBuffer(width, height, std::move(data));
}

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
    window.setWindowTitle("Dynamic Axis Rendering - DAR-6 Test");
    
    // Create ViewportRenderer with error handling
    try {
        ViewportRenderer* renderer = new ViewportRenderer(&window,
                                                         config.initialXMin,
                                                         config.initialXMax,
                                                         config.initialYMin,
                                                         config.initialYMax);
        window.setCentralWidget(renderer);
        
        // Set fixed window size using configuration
        window.setFixedSize(config.viewportWidth, config.viewportHeight);
        window.show();
        
        // === DAR-6 Testing: Create and upload test patterns ===
        std::cout << "\n=== DAR-6 Testing ===" << std::endl;
        
        // Test 1: Upload checkerboard pattern (800x800)
        std::cout << "\nTest 1: Uploading checkerboard pattern (800×800)..." << std::endl;
        auto startTime = std::chrono::high_resolution_clock::now();
        PixelBuffer testPattern = createTestPattern(800, 800);
        renderer->updatePixelBuffer(testPattern);
        auto endTime = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
        std::cout << "Upload time: " << duration.count() << " ms" << std::endl;
        
        if (duration.count() < 16) {
            std::cout << "✓ Performance test passed (< 16ms for 60 FPS)" << std::endl;
        } else {
            std::cout << "⚠ Performance warning: Upload took longer than 16ms" << std::endl;
        }
        
        // Test 2: Switch to gradient pattern after 3 seconds
        QTimer* switchTimer = new QTimer(&window);
        QObject::connect(switchTimer, &QTimer::timeout, [renderer]() {
            std::cout << "\nTest 2: Switching to gradient pattern..." << std::endl;
            auto startTime = std::chrono::high_resolution_clock::now();
            PixelBuffer gradientPattern = createGradientPattern(800, 800);
            renderer->updatePixelBuffer(gradientPattern);
            auto endTime = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
            std::cout << "Upload time (same size): " << duration.count() << " ms" << std::endl;
        });
        switchTimer->setSingleShot(true);
        switchTimer->start(3000);
        
        // Test 3: Switch back to checkerboard after another 3 seconds
        QTimer* switchBackTimer = new QTimer(&window);
        QObject::connect(switchBackTimer, &QTimer::timeout, [renderer]() {
            std::cout << "\nTest 3: Switching back to checkerboard pattern..." << std::endl;
            PixelBuffer testPattern = createTestPattern(800, 800);
            renderer->updatePixelBuffer(testPattern);
        });
        switchBackTimer->setSingleShot(true);
        switchBackTimer->start(6000);
        
        // Test 4: Test smaller buffer size after 9 seconds
        QTimer* resizeTimer = new QTimer(&window);
        QObject::connect(resizeTimer, &QTimer::timeout, [renderer]() {
            std::cout << "\nTest 4: Testing smaller buffer (400×400)..." << std::endl;
            auto startTime = std::chrono::high_resolution_clock::now();
            PixelBuffer smallPattern = createTestPattern(400, 400);
            renderer->updatePixelBuffer(smallPattern);
            auto endTime = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
            std::cout << "Upload time (resize): " << duration.count() << " ms" << std::endl;
        });
        resizeTimer->setSingleShot(true);
        resizeTimer->start(9000);
        
        std::cout << "\n=== Manual Testing Instructions ===" << std::endl;
        std::cout << "1. Verify checkerboard pattern displays correctly" << std::endl;
        std::cout << "2. Look for smooth color transitions (bilinear interpolation)" << std::endl;
        std::cout << "3. Pattern will switch to gradient at 3s, back at 6s, and resize at 9s" << std::endl;
        std::cout << "4. Verify no flickering or corruption during updates" << std::endl;
        std::cout << "\nFor memory leak testing, run: valgrind --leak-check=full ./dynamic_axis" << std::endl;
        std::cout << "=====================================\n" << std::endl;
        
        return app.exec();
    } catch (const std::exception& e) {
        // Handle OpenGL initialization failure
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
}
