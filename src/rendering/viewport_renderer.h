#ifndef VIEWPORT_RENDERER_H
#define VIEWPORT_RENDERER_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QWheelEvent>
#include <QMouseEvent>
#include "../data/pixel_buffer.h"
#include "../interaction/viewport_state.h"
#include "coordinate_mapper.h"
#include "../data/data_refresh_manager.h"
#include "../data/data_worker.h"

// Forward declarations
struct AppConfig;
class IDataProvider;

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
 * Current Implementation:
 * - DAR-5: OpenGL context initialization with version checking
 * - DAR-6: Shader compilation, texture management, and rendering pipeline
 *   - GLSL vertex and fragment shaders with bilinear interpolation
 *   - Quad geometry with VAO/VBO/EBO
 *   - Efficient texture upload with glTexImage2D/glTexSubImage2D
 *   - Full-screen textured quad rendering
 *   - Resource cleanup and error checking
 * 
 * Next Steps:
 * - DAR-7: Coordinate mapping and transformation matrix
 */
class ViewportRenderer : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT

public:
    /**
     * @brief Constructor
     * @param parent Parent widget (typically QMainWindow)
     * @param config Application configuration for viewport initialization
     * @param dataProvider Data provider for background generation (not owned)
     */
    explicit ViewportRenderer(QWidget* parent, const AppConfig& config, IDataProvider* dataProvider);
    
    /**
     * @brief Destructor
     */
    ~ViewportRenderer() override;
    
    /**
     * @brief Update the pixel buffer for rendering
     * 
     * Thread-safe method to receive pixel buffer updates from worker threads.
     * Makes a copy of the buffer to ensure thread safety. Uploads the pixel
     * data to the GPU texture and triggers a repaint.
     * 
     * Implementation (DAR-6):
     * - Makes OpenGL context current
     * - Copies pixel buffer (thread-safe)
     * - Uploads to GPU texture (optimized path for same-size updates)
     * - Triggers widget repaint
     * 
     * @param buffer The new pixel buffer to display
     */
    void updatePixelBuffer(const PixelBuffer& buffer);
    
    /**
     * @brief Get coordinate mapper for coordinate transformations
     * @return Reference to the coordinate mapper
     */
    CoordinateMapper& getCoordinateMapper();
    
    /**
     * @brief Get coordinate mapper for coordinate transformations (const version)
     * @return Const reference to the coordinate mapper
     */
    const CoordinateMapper& getCoordinateMapper() const;
    
    /**
     * @brief Get data refresh manager for testing and integration
     * @return Pointer to the data refresh manager
     */
    DataRefreshManager* getRefreshManager();
    
    /**
     * @brief Get data refresh manager for testing and integration (const version)
     * @return Const pointer to the data refresh manager
     */
    const DataRefreshManager* getRefreshManager() const;
    
    /**
     * @brief Get data worker for testing and integration
     * @return Pointer to the data worker
     */
    DataWorker* getDataWorker();
    
    /**
     * @brief Get data worker for testing and integration (const version)
     * @return Const pointer to the data worker
     */
    const DataWorker* getDataWorker() const;
    
    /**
     * @brief Reset viewport to initial configuration
     * 
     * Resets the viewport to its initial state:
     * - Zoom level = 1.0
     * - Pan offset = (0.0, 0.0)
     * - Bounds = initial bounds from config
     * - Triggers immediate data refresh
     * - Emits viewportStateChanged signal
     * 
     * Called by MainWindow reset button (DAR-14).
     */
    void resetViewport();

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
     * 
     * Implementation (DAR-6):
     * - Clears viewport to background color
     * - Binds shader program and sets uniforms
     * - Binds pixel buffer texture
     * - Renders textured quad with bilinear interpolation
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
    
    /**
     * @brief Handle mouse wheel events for zoom interaction
     * @param event Wheel event containing delta and cursor position
     * 
     * Implementation (DAR-9):
     * - Converts cursor position to world coordinates
     * - Calculates discrete zoom factor from wheel delta
     * - Applies zoom to ViewportState centered on cursor position
     * - Synchronizes CoordinateMapper with new state
     * - Triggers repaint for immediate visual feedback
     */
    void wheelEvent(QWheelEvent* event) override;
    
    /**
     * @brief Handle mouse press events for pan interaction
     * @param event Mouse event containing button and position
     * 
     * Implementation (DAR-10):
     * - Initiates panning on left button press
     * - Records starting mouse position
     * - Sets interaction mode to PANNING
     * - Changes cursor to closed hand
     */
    void mousePressEvent(QMouseEvent* event) override;
    
    /**
     * @brief Handle mouse move events for pan interaction
     * @param event Mouse event containing current position
     * 
     * Implementation (DAR-10):
     * - Calculates screen delta from last position
     * - Converts screen delta to world coordinates
     * - Applies pan with inverted delta (drag right = pan left)
     * - Synchronizes CoordinateMapper and triggers repaint
     */
    void mouseMoveEvent(QMouseEvent* event) override;
    
    /**
     * @brief Handle mouse release events for pan interaction
     * @param event Mouse event containing button information
     * 
     * Implementation (DAR-10):
     * - Ends panning on left button release
     * - Restores interaction mode to IDLE
     * - Changes cursor back to open hand
     */
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    /**
     * @brief Compile a shader from source code
     * @param type Shader type (GL_VERTEX_SHADER or GL_FRAGMENT_SHADER)
     * @param source GLSL source code
     * @return Compiled shader object ID
     * @throws std::runtime_error if compilation fails
     */
    GLuint compileShader(GLenum type, const char* source);
    
    /**
     * @brief Link vertex and fragment shaders into a program
     * @param vertexShader Compiled vertex shader ID
     * @param fragmentShader Compiled fragment shader ID
     * @throws std::runtime_error if linking fails
     */
    void linkShaderProgram(GLuint vertexShader, GLuint fragmentShader);
    
    /**
     * @brief Check for OpenGL errors (debug builds only)
     * @param operation Description of the operation being checked
     */
    void checkGLError(const char* operation);
    
    /**
     * @brief Calculate discrete zoom factor from wheel delta
     * @param wheelDelta Mouse wheel angle delta (typically ±120 per notch)
     * @return Zoom multiplier factor (>1.0 for zoom in, <1.0 for zoom out)
     * 
     * Implements discrete zoom steps using configured zoom step factor (default 4.0×).
     * Positive wheel delta (scroll up) zooms in, negative (scroll down) zooms out.
     */
    long double calculateDiscreteZoomFactor(int wheelDelta) const;
    
    /**
     * @brief Synchronize CoordinateMapper from ViewportState
     * 
     * Updates CoordinateMapper with current zoom level and pan offset from
     * ViewportState (the source of truth). Called after any ViewportState modification.
     */
    void syncCoordinateMapper();
    
    // Pixel buffer data
    PixelBuffer m_pixelBuffer;  ///< Current pixel buffer (thread-safe copy)
    
    // Shader program and uniforms
    GLuint m_shaderProgram;     ///< Compiled and linked shader program
    GLint m_mvpMatrixLoc;       ///< Uniform location for MVP matrix
    GLint m_textureSamplerLoc;  ///< Uniform location for texture sampler
    
    // Geometry buffers
    GLuint m_vao;  ///< Vertex Array Object
    GLuint m_vbo;  ///< Vertex Buffer Object (interleaved position + texcoord)
    GLuint m_ebo;  ///< Element Buffer Object (indices)
    
    // Texture management
    GLuint m_texture;      ///< OpenGL texture object
    int m_textureWidth;    ///< Current texture width
    int m_textureHeight;   ///< Current texture height
    
    // State management (DAR-8, DAR-9)
    ViewportState m_viewportState;      ///< Viewport state (source of truth for zoom/pan)
    CoordinateMapper m_coordinateMapper;  ///< Coordinate transformation manager
    
    // Configuration
    long double m_zoomStepFactor;  ///< Discrete zoom step factor from AppConfig
    
    // Pan interaction state (DAR-10)
    bool m_isPanning;      ///< Flag indicating active pan operation
    QPoint m_lastMousePos;  ///< Last recorded mouse position for delta calculation
    
    // Texture bounds tracking (after DAR-12)
    long double m_textureXMin;  ///< World X min that current texture represents
    long double m_textureXMax;  ///< World X max that current texture represents
    long double m_textureYMin;  ///< World Y min that current texture represents
    long double m_textureYMax;  ///< World Y max that current texture represents
    bool m_textureHasBounds;  ///< True if texture bounds are valid
    
    // Data refresh management (DAR-11)
    DataRefreshManager* m_refreshManager;  ///< Manages debounced refresh requests (owned)
    
    // Background data generation (DAR-12)
    DataWorker* m_dataWorker;  ///< Background worker for data generation (owned)
    
signals:
    /**
     * @brief Signal emitted when viewport state changes (zoom/pan/reset)
     * @param xMin Minimum X coordinate of visible area
     * @param xMax Maximum X coordinate of visible area
     * @param yMin Minimum Y coordinate of visible area
     * @param yMax Maximum Y coordinate of visible area
     * @param zoomLevel Current zoom level (1.0 = default, 2.0 = 2× magnification)
     * 
     * Emitted after viewport transformations to update UI coordinate display.
     * Connected to MainWindow for real-time coordinate updates (DAR-14).
     */
    void viewportStateChanged(long double xMin, long double xMax, long double yMin, long double yMax, long double zoomLevel);
    
private slots:
    /**
     * @brief Handle data generation errors
     * @param errorMessage Error message from worker
     */
    void onGenerationError(const QString& errorMessage);
};

#endif // VIEWPORT_RENDERER_H

