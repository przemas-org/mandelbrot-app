#ifndef VIEWPORT_RENDERER_H
#define VIEWPORT_RENDERER_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include "../data/pixel_buffer.h"

/**
 * @brief OpenGL rendering widget for displaying pixel buffers
 * 
 * This class provides GPU-accelerated rendering of PixelBuffer data using
 * OpenGL 3.3+ Core Profile. It inherits from QOpenGLWidget for Qt integration
 * and QOpenGLFunctions_3_3_Core for modern OpenGL function access.
 * 
 * Requirements:
 * - OpenGL 3.3 or higher
 * - Core Profile (no deprecated fixed-function pipeline)
 * 
 * Current Implementation (DAR-5):
 * - Basic OpenGL context initialization with version checking
 * - Clear color rendering (dark gray background)
 * - Viewport resize handling
 * - Pixel buffer update interface (rendering in DAR-6)
 */
class ViewportRenderer : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT

public:
    /**
     * @brief Constructor
     * @param parent Parent widget (typically QMainWindow)
     */
    explicit ViewportRenderer(QWidget* parent = nullptr);
    
    /**
     * @brief Destructor
     */
    ~ViewportRenderer() override;
    
    /**
     * @brief Update the pixel buffer for rendering
     * 
     * Thread-safe method to receive pixel buffer updates from worker threads.
     * Makes a copy of the buffer to ensure thread safety. Triggers a repaint.
     * 
     * @param buffer The new pixel buffer to display
     * 
     * Note: Actual texture upload will be implemented in DAR-6
     */
    void updatePixelBuffer(const PixelBuffer& buffer);

protected:
    /**
     * @brief Initialize OpenGL context and resources
     * 
     * Called once when the OpenGL context is first made current.
     * Performs version checking and initializes OpenGL state.
     * 
     * @throws std::runtime_error if OpenGL version < 3.3 or initialization fails
     */
    void initializeGL() override;
    
    /**
     * @brief Render the scene
     * 
     * Called whenever the widget needs to be repainted.
     * Currently clears to background color (texture rendering in DAR-6).
     */
    void paintGL() override;
    
    /**
     * @brief Handle viewport resize
     * @param w New viewport width in pixels
     * @param h New viewport height in pixels
     * 
     * Updates the OpenGL viewport to match the new widget size.
     */
    void resizeGL(int w, int h) override;

private:
    PixelBuffer m_pixelBuffer;  ///< Current pixel buffer (thread-safe copy)
};

#endif // VIEWPORT_RENDERER_H

