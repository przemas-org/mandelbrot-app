#include <QApplication>
#include <QMainWindow>
#include <QOpenGLWidget>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    // Create main window
    QMainWindow window;
    window.setWindowTitle("Dynamic Axis Rendering");
    
    // Create OpenGL widget as central widget
    QOpenGLWidget* glWidget = new QOpenGLWidget(&window);
    window.setCentralWidget(glWidget);
    
    // Set fixed window size (800x800 viewport)
    window.setFixedSize(800, 800);
    window.show();
    
    return app.exec();
}
