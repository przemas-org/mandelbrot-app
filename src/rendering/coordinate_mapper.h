#ifndef COORDINATE_MAPPER_H
#define COORDINATE_MAPPER_H

#include <utility>

/**
 * @brief Manages coordinate transformations between screen space and world coordinates
 * 
 * This class provides bidirectional coordinate mapping with support for zoom and pan
 * transformations. It maintains internal state for current viewport dimensions, zoom
 * level, and pan offset, ensuring mathematical correctness and precision at extreme
 * zoom levels (up to 10000x).
 * 
 * Coordinate Systems:
 * - Screen Space: Origin at top-left (0,0), Y increases downward, integer pixels
 * - World Space: Cartesian coordinates, center-based, Y increases upward, long double precision
 * 
 * Requirements (DAR-7):
 * - Screen-to-world and world-to-screen conversions are invertible
 * - Default mapping: X[-2.0, 1.0], Y[-1.5, 1.5] → 800×800 viewport
 * - Zoom precision maintained at 10000x magnification
 * - Pan constraints keep viewport center within initial bounds
 * - OpenGL transformation matrix generation for shader rendering
 */
class CoordinateMapper {
public:
    /**
     * @brief Constructor with initial coordinate bounds
     * @param initialXMin Minimum X coordinate of initial world bounds
     * @param initialXMax Maximum X coordinate of initial world bounds
     * @param initialYMin Minimum Y coordinate of initial world bounds
     * @param initialYMax Maximum Y coordinate of initial world bounds
     * @param viewportWidth Initial viewport width in pixels
     * @param viewportHeight Initial viewport height in pixels
     * @param maxZoomLevel Maximum zoom level
     */
    CoordinateMapper(long double initialXMin, long double initialXMax,
                     long double initialYMin, long double initialYMax,
                     int viewportWidth = 800, int viewportHeight = 800,
                     long double maxZoomLevel = 10000.0);
    
    /**
     * @brief Convert screen pixel coordinates to world coordinates
     * @param screenX Horizontal screen coordinate (pixels from left edge)
     * @param screenY Vertical screen coordinate (pixels from top edge)
     * @return Pair of (worldX, worldY) coordinates
     * 
     * Accounts for current zoom level and pan offset. Screen coordinates outside
     * viewport bounds are extrapolated using the same linear transformation.
     */
    std::pair<long double, long double> screenToWorld(int screenX, int screenY) const;
    
    /**
     * @brief Convert world coordinates to screen pixel coordinates
     * @param worldX Horizontal world coordinate
     * @param worldY Vertical world coordinate
     * @return Pair of (screenX, screenY) pixel coordinates
     * 
     * Inverse of screenToWorld(). World coordinates outside visible bounds
     * will map to screen coordinates outside viewport (may be negative or > viewport size).
     */
    std::pair<int, int> worldToScreen(long double worldX, long double worldY) const;
    
    /**
     * @brief Generate OpenGL transformation matrix for current view
     * @param matrix Output buffer for 4×4 column-major matrix (16 floats)
     * 
     * Generates orthographic projection matrix that maps current world coordinate
     * bounds to Normalized Device Coordinates (NDC: -1 to +1). This matrix replaces
     * the identity matrix in the shader's u_mvpMatrix uniform.
     * 
     * Matrix structure (column-major):
     * | 2/(R-L)    0        0      -(R+L)/(R-L) |
     * | 0          2/(T-B)  0      -(T+B)/(T-B) |
     * | 0          0       -1       0           |
     * | 0          0        0       1           |
     * 
     * Where L=currentXMin, R=currentXMax, B=currentYMin, T=currentYMax
     */
    void calculateViewMatrix(float* matrix) const;
    
    /**
     * @brief Validate coordinate bounds for correctness
     * @param xMin Minimum X coordinate
     * @param xMax Maximum X coordinate
     * @param yMin Minimum Y coordinate
     * @param yMax Maximum Y coordinate
     * @return true if bounds are valid (min < max for both axes), false otherwise
     */
    bool validateBounds(long double xMin, long double xMax, long double yMin, long double yMax) const;
    
    /**
     * @brief Set zoom level and recalculate view bounds
     * @param zoomLevel Zoom factor (1.0 = default, 2.0 = 2× magnification, etc.)
     * 
     * Zoom is applied around the current viewport center. The visible coordinate
     * range is inversely proportional to zoom level (2× zoom = half the range).
     * Zoom is clamped to valid range and pan constraints are reapplied.
     */
    void setZoom(long double zoomLevel);
    
    /**
     * @brief Set pan offset and recalculate view bounds
     * @param panX Horizontal pan offset in world coordinates
     * @param panY Vertical pan offset in world coordinates
     * 
     * Pan moves the viewport center in world space. Center-constrained panning
     * ensures the viewport center stays within initial coordinate bounds.
     */
    void setPan(long double panX, long double panY);
    
    /**
     * @brief Reset to initial state (zoom=1.0, pan=0.0, center at initial bounds center)
     */
    void reset();
    
    /**
     * @brief Update viewport dimensions (call when window resizes)
     * @param width New viewport width in pixels
     * @param height New viewport height in pixels
     */
    void setViewportSize(int width, int height);
    
    /**
     * @brief Get current zoom level
     * @return Current zoom factor (1.0 = default)
     */
    long double getZoomLevel() const;
    
    /**
     * @brief Get current visible coordinate bounds
     * @param xMin Output: minimum X coordinate of visible area
     * @param xMax Output: maximum X coordinate of visible area
     * @param yMin Output: minimum Y coordinate of visible area
     * @param yMax Output: maximum Y coordinate of visible area
     */
    void getCurrentBounds(long double& xMin, long double& xMax, long double& yMin, long double& yMax) const;

private:
    /**
     * @brief Recalculate current view bounds from zoom, pan, and constraints
     * 
     * Applies zoom around viewport center, applies pan offset, then constrains
     * the center point to stay within initial bounds. Updates m_currentXMin/Max
     * and m_currentYMin/Max.
     */
    void updateCurrentBounds();
    
    // Initial coordinate bounds (never changed after construction)
    long double m_initialXMin;
    long double m_initialXMax;
    long double m_initialYMin;
    long double m_initialYMax;
    
    // Current viewport dimensions (screen pixels)
    int m_viewportWidth;
    int m_viewportHeight;
    
    // Zoom and pan state
    long double m_zoomLevel;    ///< Current zoom factor (1.0 = default)
    long double m_panX;         ///< Pan offset in X (world coordinates)
    long double m_panY;         ///< Pan offset in Y (world coordinates)
    
    // Zoom limits (from AppConfig defaults)
    long double m_minZoomLevel;  ///< Minimum zoom level (0.1)
    long double m_maxZoomLevel;  ///< Maximum zoom level (10000.0)
    
    // Current visible bounds (calculated from zoom + pan + constraints)
    long double m_currentXMin;
    long double m_currentXMax;
    long double m_currentYMin;
    long double m_currentYMax;
};

#endif // COORDINATE_MAPPER_H

