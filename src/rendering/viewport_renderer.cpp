#include "viewport_renderer.h"
#include <iostream>
#include <stdexcept>
#include <string>

ViewportRenderer::ViewportRenderer(QWidget* parent)
    : QOpenGLWidget(parent)
    , m_pixelBuffer()
{
    // Constructor - OpenGL initialization happens in initializeGL()
}

ViewportRenderer::~ViewportRenderer() {
    // Make context current for cleanup
    makeCurrent();
    
    // Future cleanup: delete textures, shaders, buffers (DAR-6)
    
    doneCurrent();
}

void ViewportRenderer::initializeGL() {
    // Initialize OpenGL function pointers
    if (!initializeOpenGLFunctions()) {
        std::cerr << "Error: Failed to initialize OpenGL functions" << std::endl;
        throw std::runtime_error("OpenGL initialization failed");
    }
    
    // Check OpenGL version (require 3.3+)
    GLint major = 0, minor = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);
    
    std::cout << "OpenGL Version: " << major << "." << minor << std::endl;
    
    if (major < 3 || (major == 3 && minor < 3)) {
        std::string error = "Error: OpenGL 3.3+ required, got " + 
                          std::to_string(major) + "." + std::to_string(minor);
        std::cerr << error << std::endl;
        throw std::runtime_error(error);
    }
    
    // Initialize OpenGL state
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);  // Dark gray background
    
    // Future initialization (DAR-6):
    // - Compile and link shaders
    // - Create vertex buffer objects for quad geometry
    // - Create texture object
    // - Set texture parameters
    
    std::cout << "ViewportRenderer: OpenGL initialization successful" << std::endl;
}

void ViewportRenderer::paintGL() {
    // Clear the viewport to background color
    glClear(GL_COLOR_BUFFER_BIT);
    
    // Future rendering (DAR-6):
    // - Bind shader program
    // - Bind texture with current pixel buffer data
    // - Set transformation matrix uniforms
    // - Draw textured quad
}

void ViewportRenderer::resizeGL(int w, int h) {
    // Update OpenGL viewport to match widget size
    glViewport(0, 0, w, h);
    
    // Future updates (DAR-7):
    // - Update projection matrix
    // - Recalculate aspect ratio if needed
}

void ViewportRenderer::updatePixelBuffer(const PixelBuffer& buffer) {
    // Make a thread-safe copy of the pixel buffer
    // PixelBuffer's copy constructor handles mutex locking
    m_pixelBuffer = buffer;
    
    // Future implementation (DAR-6):
    // - Upload pixel data to OpenGL texture
    // - Handle texture resize if dimensions changed
    
    // Trigger a repaint
    update();
}

