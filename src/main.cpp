#include <QApplication>
#include <QMainWindow>
#include <QOpenGLWidget>
#include "config.h"
#include <cstdlib>

int main(int argc, char *argv[]) {
    // Load and validate configuration
    AppConfig config = AppConfig::createDefault();
    std::string errorMessage;
    
    if (!config.validate(errorMessage)) {
        AppConfig::printErrorToStderr(errorMessage);
        return EXIT_FAILURE;
    }
    
    QApplication app(argc, argv);
    
    // Create main window
    QMainWindow window;
    window.setWindowTitle("Dynamic Axis Rendering");
    
    // Create OpenGL widget as central widget
    QOpenGLWidget* glWidget = new QOpenGLWidget(&window);
    window.setCentralWidget(glWidget);
    
    // Set fixed window size using configuration
    window.setFixedSize(config.viewportWidth, config.viewportHeight);
    window.show();
    
    return app.exec();
}
