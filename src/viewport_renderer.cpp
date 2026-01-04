#include "viewport_renderer.h"
#include "../config.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <cmath>

// GLSL Vertex Shader Source
static const char* vertexShaderSource = R"(
#version 330 core

layout(location = 0) in vec2 a_position;
layout(location = 1) in vec2 a_texCoord;

uniform mat4 u_mvpMatrix;

out vec2 v_texCoord;

void main() {
    gl_Position = u_mvpMatrix * vec4(a_position, 0.0, 1.0);
    v_texCoord = a_texCoord;
}
)";

// GLSL Fragment Shader Source
static const char* fragmentShaderSource = R"(
#version 330 core

in vec2 v_texCoord;

uniform sampler2D u_texture;

out vec4 fragColor;

void main() {
    fragColor = texture(u_texture, v_texCoord);
}
)";

ViewportRenderer::ViewportRenderer(QWidget* parent, const AppConfig& config, IDataProvider* dataProvider)
    : QOpenGLWidget(parent)
    , m_pixelBuffer()
    , m_shaderProgram(0)
    , m_mvpMatrixLoc(-1)
    , m_textureSamplerLoc(-1)
    , m_vao(0)
    , m_vbo(0)
    , m_ebo(0)
    , m_texture(0)
    , m_textureWidth(0)
    , m_textureHeight(0)
    , m_viewportState(config)
    , m_coordinateMapper(config.initialXMin, config.initialXMax, 
                        config.initialYMin, config.initialYMax, 
                        config.viewportWidth, config.viewportHeight)
    , m_zoomStepFactor(config.zoomStepFactor)
    , m_isPanning(false)
    , m_lastMousePos(0, 0)
    , m_textureXMin(0.0)
    , m_textureXMax(0.0)
    , m_textureYMin(0.0)
    , m_textureYMax(0.0)
    , m_textureHasBounds(false)
    , m_refreshManager(nullptr)
    , m_dataWorker(nullptr)
{
    // Configure OpenGL surface format with MSAA before context creation
    QSurfaceFormat format;
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    if (config.msaaSamples > 0) {
        format.setSamples(config.msaaSamples);
        std::cout << "Requesting MSAA with " << config.msaaSamples << " samples" << std::endl;
    } else {
        std::cout << "MSAA disabled (samples = 0)" << std::endl;
    }
    setFormat(format);
    
    // Constructor - OpenGL initialization happens in initializeGL()
    // Synchronize CoordinateMapper with initial ViewportState
    syncCoordinateMapper();
    
    // Set default cursor for pan interaction (DAR-10)
    setCursor(Qt::OpenHandCursor);
    setMouseTracking(true);  // Enable mouse move events without button press
    
    // Create DataRefreshManager (DAR-11)
    // Parent is 'this' so Qt ownership will handle cleanup
    m_refreshManager = new DataRefreshManager(&m_viewportState, config, this);
    
    // Create DataWorker (DAR-12)
    // Parent is 'this' so Qt ownership will handle cleanup
    m_dataWorker = new DataWorker(dataProvider, config.viewportWidth, config.viewportHeight, this);
    
    // Connect DataRefreshManager to DataWorker
    connect(m_refreshManager, &DataRefreshManager::refreshRequested,
            m_dataWorker, &DataWorker::requestGeneration);
    
    // Connect DataWorker to ViewportRenderer
    connect(m_dataWorker, &DataWorker::dataReady,
            this, &ViewportRenderer::updatePixelBuffer);
    connect(m_dataWorker, &DataWorker::generationError,
            this, &ViewportRenderer::onGenerationError);
}

ViewportRenderer::~ViewportRenderer() {
    // Make context current for cleanup
    makeCurrent();
    
    // Delete OpenGL resources
    if (m_texture) {
        glDeleteTextures(1, &m_texture);
        m_texture = 0;
    }
    
    if (m_vbo) {
        glDeleteBuffers(1, &m_vbo);
        m_vbo = 0;
    }
    
    if (m_ebo) {
        glDeleteBuffers(1, &m_ebo);
        m_ebo = 0;
    }
    
    if (m_vao) {
        glDeleteVertexArrays(1, &m_vao);
        m_vao = 0;
    }
    
    if (m_shaderProgram) {
        glDeleteProgram(m_shaderProgram);
        m_shaderProgram = 0;
    }
    
    std::cout << "ViewportRenderer: OpenGL resources cleaned up" << std::endl;
    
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
    
    // Verify MSAA configuration
    QSurfaceFormat actualFormat = format();
    int actualSamples = actualFormat.samples();
    std::cout << "MSAA: Achieved " << actualSamples << " samples";
    if (actualSamples > 0) {
        std::cout << " (antialiasing enabled)";
    } else {
        std::cout << " (antialiasing disabled)";
    }
    std::cout << std::endl;
    
    // Initialize OpenGL state
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);  // Dark gray background
    
    // === DAR-6: Shader Compilation ===
    std::cout << "Compiling shaders..." << std::endl;
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    linkShaderProgram(vertexShader, fragmentShader);
    
    // Clean up shader objects (no longer needed after linking)
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    checkGLError("shader compilation");
    
    // === DAR-6: Quad Geometry Setup ===
    std::cout << "Setting up quad geometry..." << std::endl;
    
    // Quad vertices (position + texture coordinates, interleaved)
    // Format: [x, y, u, v] per vertex
    float vertices[] = {
        // Position (NDC)  Texture Coords
        -1.0f,  1.0f,     0.0f, 0.0f,  // Top-left
         1.0f,  1.0f,     1.0f, 0.0f,  // Top-right
         1.0f, -1.0f,     1.0f, 1.0f,  // Bottom-right
        -1.0f, -1.0f,     0.0f, 1.0f   // Bottom-left
    };
    
    // Indices for two triangles forming a quad
    unsigned int indices[] = {
        0, 1, 2,  // First triangle
        2, 3, 0   // Second triangle
    };
    
    // Generate and bind VAO
    glGenVertexArrays(1, &m_vao);
    glBindVertexArray(m_vao);
    
    // Generate and bind VBO
    glGenBuffers(1, &m_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    
    // Generate and bind EBO
    glGenBuffers(1, &m_ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    
    // Configure vertex attributes
    // Position attribute (location = 0)
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Texture coordinate attribute (location = 1)
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    // Unbind VAO (good practice)
    glBindVertexArray(0);
    checkGLError("geometry setup");
    
    // === DAR-6: Texture Creation ===
    std::cout << "Creating texture..." << std::endl;
    glGenTextures(1, &m_texture);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    
    // Set texture parameters for bilinear interpolation
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    // Initialize texture dimensions to zero (no texture data yet)
    m_textureWidth = 0;
    m_textureHeight = 0;
    
    glBindTexture(GL_TEXTURE_2D, 0);
    checkGLError("texture creation");
    
    std::cout << "ViewportRenderer: OpenGL initialization successful" << std::endl;
}

void ViewportRenderer::paintGL() {
    // Clear the viewport to background color
    glClear(GL_COLOR_BUFFER_BIT);
    
    // Skip rendering if no texture data uploaded yet
    if (m_textureWidth <= 0 || m_textureHeight <= 0) {
        return;
    }
    
    // Use shader program
    glUseProgram(m_shaderProgram);
    
    // Calculate transformation matrix based on texture bounds vs current viewport bounds
    float mvpMatrix[16];
    
    if (!m_textureHasBounds) {
        // No texture yet, use identity
        mvpMatrix[0] = 1.0f; mvpMatrix[1] = 0.0f; mvpMatrix[2] = 0.0f; mvpMatrix[3] = 0.0f;
        mvpMatrix[4] = 0.0f; mvpMatrix[5] = 1.0f; mvpMatrix[6] = 0.0f; mvpMatrix[7] = 0.0f;
        mvpMatrix[8] = 0.0f; mvpMatrix[9] = 0.0f; mvpMatrix[10] = 1.0f; mvpMatrix[11] = 0.0f;
        mvpMatrix[12] = 0.0f; mvpMatrix[13] = 0.0f; mvpMatrix[14] = 0.0f; mvpMatrix[15] = 1.0f;
    } else {
        // Get current viewport bounds
        long double currentXMin, currentXMax, currentYMin, currentYMax;
        m_viewportState.getCurrentBounds(currentXMin, currentXMax, currentYMin, currentYMax);
        
        // Check if texture bounds match current bounds
        const long double epsilon = 1e-9;
        bool boundsMatch = (std::abs(m_textureXMin - currentXMin) < epsilon &&
                           std::abs(m_textureXMax - currentXMax) < epsilon &&
                           std::abs(m_textureYMin - currentYMin) < epsilon &&
                           std::abs(m_textureYMax - currentYMax) < epsilon);
        
        if (boundsMatch) {
            // Texture bounds match current viewport - use identity (fills viewport)
            mvpMatrix[0] = 1.0f; mvpMatrix[1] = 0.0f; mvpMatrix[2] = 0.0f; mvpMatrix[3] = 0.0f;
            mvpMatrix[4] = 0.0f; mvpMatrix[5] = 1.0f; mvpMatrix[6] = 0.0f; mvpMatrix[7] = 0.0f;
            mvpMatrix[8] = 0.0f; mvpMatrix[9] = 0.0f; mvpMatrix[10] = 1.0f; mvpMatrix[11] = 0.0f;
            mvpMatrix[12] = 0.0f; mvpMatrix[13] = 0.0f; mvpMatrix[14] = 0.0f; mvpMatrix[15] = 1.0f;
        } else {
            // Texture bounds differ from current viewport - calculate transformation
            // Map texture's world bounds to current viewport's NDC space
            
            // Calculate how texture bounds map to current viewport in NDC [-1, 1]
            // Formula: NDC_x = 2 * (texture_x - current_min) / (current_max - current_min) - 1
            
            long double currentRangeX = currentXMax - currentXMin;
            long double currentRangeY = currentYMax - currentYMin;
            
            // Scale factors: how much to scale the texture
            long double scaleX = (m_textureXMax - m_textureXMin) / currentRangeX;
            long double scaleY = (m_textureYMax - m_textureYMin) / currentRangeY;
            
            // Translation: where to position the texture in NDC space
            long double textureCenterX = (m_textureXMin + m_textureXMax) / 2.0;
            long double textureCenterY = (m_textureYMin + m_textureYMax) / 2.0;
            long double currentCenterX = (currentXMin + currentXMax) / 2.0;
            long double currentCenterY = (currentYMin + currentYMax) / 2.0;
            
            long double translateX = 2.0 * (textureCenterX - currentCenterX) / currentRangeX;
            long double translateY = 2.0 * (textureCenterY - currentCenterY) / currentRangeY;
            
            // Build transformation matrix (scale then translate)
            mvpMatrix[0] = static_cast<float>(scaleX); mvpMatrix[1] = 0.0f; mvpMatrix[2] = 0.0f; mvpMatrix[3] = 0.0f;
            mvpMatrix[4] = 0.0f; mvpMatrix[5] = static_cast<float>(scaleY); mvpMatrix[6] = 0.0f; mvpMatrix[7] = 0.0f;
            mvpMatrix[8] = 0.0f; mvpMatrix[9] = 0.0f; mvpMatrix[10] = 1.0f; mvpMatrix[11] = 0.0f;
            mvpMatrix[12] = static_cast<float>(translateX); mvpMatrix[13] = static_cast<float>(translateY); mvpMatrix[14] = 0.0f; mvpMatrix[15] = 1.0f;
        }
    }
    glUniformMatrix4fv(m_mvpMatrixLoc, 1, GL_FALSE, mvpMatrix);
    
    // Bind texture to texture unit 0
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glUniform1i(m_textureSamplerLoc, 0);
    
    // Draw textured quad
    glBindVertexArray(m_vao);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
    
    checkGLError("paintGL");
}

void ViewportRenderer::resizeGL(int w, int h) {
    // Update OpenGL viewport to match widget size
    glViewport(0, 0, w, h);
    
    // Update coordinate mapper with new viewport dimensions (DAR-7)
    m_coordinateMapper.setViewportSize(w, h);
    
    // Update DataWorker buffer dimensions to match actual viewport
    if (m_dataWorker) {
        m_dataWorker->setViewportDimensions(w, h);
        
        // Trigger immediate data refresh with new dimensions
        m_refreshManager->triggerRefresh();
    }
}

void ViewportRenderer::updatePixelBuffer(const PixelBuffer& buffer) {
    // Make context current for OpenGL operations
    makeCurrent();
    
    // Make a thread-safe copy of the pixel buffer
    // PixelBuffer's copy constructor handles mutex locking
    m_pixelBuffer = buffer;
    
    // Get buffer dimensions and data
    int width = m_pixelBuffer.getWidth();
    int height = m_pixelBuffer.getHeight();
    std::vector<uint8_t> data = m_pixelBuffer.getData();
    
    // Skip if buffer is empty
    if (width <= 0 || height <= 0 || data.empty()) {
        doneCurrent();
        return;
    }
    
    // Bind texture for upload
    glBindTexture(GL_TEXTURE_2D, m_texture);
    
    // Check if texture needs to be resized
    if (width != m_textureWidth || height != m_textureHeight) {
        // Allocate new texture storage
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, 
                     GL_RGB, GL_UNSIGNED_BYTE, data.data());
        m_textureWidth = width;
        m_textureHeight = height;
        std::cout << "Texture resized and uploaded: " << width << "×" << height << std::endl;
    } else {
        // Update existing texture (faster path)
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height,
                        GL_RGB, GL_UNSIGNED_BYTE, data.data());
    }
    
    glBindTexture(GL_TEXTURE_2D, 0);
    checkGLError("updatePixelBuffer");
    
    // Store the viewport bounds this texture represents
    m_viewportState.getCurrentBounds(m_textureXMin, m_textureXMax, m_textureYMin, m_textureYMax);
    m_textureHasBounds = true;
    
    doneCurrent();
    
    // Trigger a repaint
    update();
}

GLuint ViewportRenderer::compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    
    // Check compilation status
    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    
    if (!success) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        
        std::vector<char> errorLog(logLength);
        glGetShaderInfoLog(shader, logLength, &logLength, errorLog.data());
        
        std::string shaderType = (type == GL_VERTEX_SHADER) ? "Vertex" : "Fragment";
        std::string error = shaderType + " shader compilation failed:\n" + 
                          std::string(errorLog.data());
        
        glDeleteShader(shader);
        std::cerr << error << std::endl;
        throw std::runtime_error(error);
    }
    
    std::cout << "Shader compiled successfully (type: " << type << ")" << std::endl;
    return shader;
}

void ViewportRenderer::linkShaderProgram(GLuint vertexShader, GLuint fragmentShader) {
    m_shaderProgram = glCreateProgram();
    glAttachShader(m_shaderProgram, vertexShader);
    glAttachShader(m_shaderProgram, fragmentShader);
    glLinkProgram(m_shaderProgram);
    
    // Check linking status
    GLint success = 0;
    glGetProgramiv(m_shaderProgram, GL_LINK_STATUS, &success);
    
    if (!success) {
        GLint logLength = 0;
        glGetProgramiv(m_shaderProgram, GL_INFO_LOG_LENGTH, &logLength);
        
        std::vector<char> errorLog(logLength);
        glGetProgramInfoLog(m_shaderProgram, logLength, &logLength, errorLog.data());
        
        std::string error = "Shader program linking failed:\n" + 
                          std::string(errorLog.data());
        
        glDeleteProgram(m_shaderProgram);
        m_shaderProgram = 0;
        std::cerr << error << std::endl;
        throw std::runtime_error(error);
    }
    
    // Get uniform locations
    m_mvpMatrixLoc = glGetUniformLocation(m_shaderProgram, "u_mvpMatrix");
    m_textureSamplerLoc = glGetUniformLocation(m_shaderProgram, "u_texture");
    
    if (m_mvpMatrixLoc == -1 || m_textureSamplerLoc == -1) {
        std::cerr << "Warning: Could not find shader uniform locations" << std::endl;
        std::cerr << "  u_mvpMatrix location: " << m_mvpMatrixLoc << std::endl;
        std::cerr << "  u_texture location: " << m_textureSamplerLoc << std::endl;
    }
    
    std::cout << "Shader program linked successfully" << std::endl;
}

void ViewportRenderer::checkGLError(const char* operation) {
#ifdef QT_DEBUG
    GLenum err;
    while ((err = glGetError()) != GL_NO_ERROR) {
        std::cerr << "OpenGL error after " << operation 
                  << ": 0x" << std::hex << err << std::dec << std::endl;
    }
#else
    (void)operation;  // Suppress unused parameter warning in release builds
#endif
}

CoordinateMapper& ViewportRenderer::getCoordinateMapper() {
    return m_coordinateMapper;
}

const CoordinateMapper& ViewportRenderer::getCoordinateMapper() const {
    return m_coordinateMapper;
}

DataRefreshManager* ViewportRenderer::getRefreshManager() {
    return m_refreshManager;
}

const DataRefreshManager* ViewportRenderer::getRefreshManager() const {
    return m_refreshManager;
}

DataWorker* ViewportRenderer::getDataWorker() {
    return m_dataWorker;
}

const DataWorker* ViewportRenderer::getDataWorker() const {
    return m_dataWorker;
}

void ViewportRenderer::resetViewport() {
    // Reset ViewportState to initial configuration
    m_viewportState.reset();
    
    // Synchronize CoordinateMapper with reset ViewportState
    syncCoordinateMapper();
    
    // Trigger immediate data refresh (skip debounce timer)
    m_refreshManager->triggerRefresh();
    
    // Trigger repaint
    update();
    
    // Emit viewport state changed signal for UI updates (DAR-14)
    long double xMin, xMax, yMin, yMax;
    m_viewportState.getCurrentBounds(xMin, xMax, yMin, yMax);
    long double zoomLevel = m_viewportState.getZoomLevel();
    emit viewportStateChanged(xMin, xMax, yMin, yMax, zoomLevel);
}

void ViewportRenderer::onGenerationError(const QString& errorMessage) {
    // Log error to stderr
    std::cerr << "Data generation error: " << errorMessage.toStdString() << std::endl;
    // Keep displaying the old buffer - don't clear or crash
}

void ViewportRenderer::wheelEvent(QWheelEvent* event) {
    // Get wheel delta (typically ±120 per notch on most mice)
    int wheelDelta = event->angleDelta().y();
    
    // Skip if no vertical wheel movement
    if (wheelDelta == 0) {
        return;
    }
    
    // Get cursor position in screen coordinates
    QPointF cursorPos = event->position();
    int screenX = static_cast<int>(cursorPos.x());
    int screenY = static_cast<int>(cursorPos.y());
    
    // Convert cursor position to world coordinates
    auto [worldX, worldY] = m_coordinateMapper.screenToWorld(screenX, screenY);
    
    // Calculate discrete zoom factor
    long double zoomFactor = calculateDiscreteZoomFactor(wheelDelta);
    
    // Apply zoom to ViewportState centered on cursor position
    m_viewportState.applyZoom(zoomFactor, worldX, worldY);
    
    // Synchronize CoordinateMapper with updated ViewportState
    syncCoordinateMapper();
    
    // Reset debounce timer for data refresh (DAR-11)
    m_refreshManager->resetTimer();
    
    // Trigger repaint for immediate visual feedback
    update();
    
    // Emit viewport state changed signal for UI updates (DAR-14)
    long double xMin, xMax, yMin, yMax;
    m_viewportState.getCurrentBounds(xMin, xMax, yMin, yMax);
    long double zoomLevel = m_viewportState.getZoomLevel();
    emit viewportStateChanged(xMin, xMax, yMin, yMax, zoomLevel);

    // Accept the event
    event->accept();
}

void ViewportRenderer::mousePressEvent(QMouseEvent* event) {
    // Only handle left button for panning
    if (event->button() == Qt::LeftButton) {
        // Cancel any pending data generation when interaction starts (DAR-12)
        m_dataWorker->cancelCurrentRequest();
        
        m_isPanning = true;
        m_lastMousePos = event->pos();
        
        // Update interaction mode to PANNING
        m_viewportState.setInteractionMode(InteractionMode::PANNING);
        
        // Change cursor to closed hand to indicate active dragging
        setCursor(Qt::ClosedHandCursor);
        
        event->accept();
    }
}

void ViewportRenderer::mouseMoveEvent(QMouseEvent* event) {
    // Only process if actively panning
    if (!m_isPanning) {
        return;
    }
    
    // Calculate screen delta from last recorded position
    QPoint currentPos = event->pos();
    int deltaScreenX = currentPos.x() - m_lastMousePos.x();
    int deltaScreenY = currentPos.y() - m_lastMousePos.y();
    
    // Convert screen delta to world delta using CoordinateMapper
    // We use two points: origin (0,0) and the delta point to get the world space distance
    auto [world1X, world1Y] = m_coordinateMapper.screenToWorld(0, 0);
    auto [world2X, world2Y] = m_coordinateMapper.screenToWorld(deltaScreenX, deltaScreenY);
    
    long double deltaWorldX = world2X - world1X;
    long double deltaWorldY = world2Y - world1Y;
    
    // Apply pan with inverted delta (drag right = pan left, revealing content to the right)
    // This is the standard pan behavior expected by users
    m_viewportState.applyPan(-deltaWorldX, -deltaWorldY);
    
    // Synchronize CoordinateMapper with updated ViewportState
    syncCoordinateMapper();
    
    // Reset debounce timer for data refresh (DAR-11)
    m_refreshManager->resetTimer();
    
    // Trigger repaint for smooth visual feedback
    update();
    
    // Emit viewport state changed signal for UI updates (DAR-14)
    long double xMin, xMax, yMin, yMax;
    m_viewportState.getCurrentBounds(xMin, xMax, yMin, yMax);
    long double zoomLevel = m_viewportState.getZoomLevel();
    emit viewportStateChanged(xMin, xMax, yMin, yMax, zoomLevel);
    
    // Update last position for next delta calculation
    m_lastMousePos = currentPos;
    
    event->accept();
}

void ViewportRenderer::mouseReleaseEvent(QMouseEvent* event) {
    // Only handle left button release to end panning
    if (event->button() == Qt::LeftButton && m_isPanning) {
        m_isPanning = false;
        
        // Restore interaction mode to IDLE
        m_viewportState.setInteractionMode(InteractionMode::IDLE);
        
        // Restore cursor to open hand (ready to drag again)
        setCursor(Qt::OpenHandCursor);
        
        event->accept();
    }
}

long double ViewportRenderer::calculateDiscreteZoomFactor(int wheelDelta) const {
    // Standard wheel unit is 120 per notch
    // Positive delta = scroll up = zoom in
    // Negative delta = scroll down = zoom out
    
    // Determine zoom direction
    if (wheelDelta > 0) {
        // Zoom in: multiply by zoom step factor
        return m_zoomStepFactor;
    } else {
        // Zoom out: divide by zoom step factor (multiply by reciprocal)
        return 1.0 / m_zoomStepFactor;
    }
}

void ViewportRenderer::syncCoordinateMapper() {
    // Get current state from ViewportState (source of truth)
    long double zoomLevel = m_viewportState.getZoomLevel();
    long double panX, panY;
    m_viewportState.getPanOffset(panX, panY);
    
    // Update CoordinateMapper to match ViewportState
    m_coordinateMapper.setZoom(zoomLevel);
    m_coordinateMapper.setPan(panX, panY);
}

