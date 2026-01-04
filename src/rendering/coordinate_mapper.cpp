#include "coordinate_mapper.h"
#include <algorithm>
#include <cmath>

CoordinateMapper::CoordinateMapper(long double initialXMin, long double initialXMax,
                                   long double initialYMin, long double initialYMax,
                                   int viewportWidth, int viewportHeight,
                                   long double maxZoomLevel)
    : m_initialXMin(initialXMin)
    , m_initialXMax(initialXMax)
    , m_initialYMin(initialYMin)
    , m_initialYMax(initialYMax)
    , m_viewportWidth(viewportWidth)
    , m_viewportHeight(viewportHeight)
    , m_zoomLevel(1.0)
    , m_panX(0.0)
    , m_panY(0.0)
    , m_minZoomLevel(0.1)
    , m_maxZoomLevel(maxZoomLevel)
    , m_currentXMin(initialXMin)
    , m_currentXMax(initialXMax)
    , m_currentYMin(initialYMin)
    , m_currentYMax(initialYMax)
{
    // Initialize current bounds to initial bounds (no zoom, no pan)
    updateCurrentBounds();
}

std::pair<long double, long double> CoordinateMapper::screenToWorld(int screenX, int screenY) const {
    // Screen origin is top-left (0, 0), Y increases downward
    // World coordinates are Cartesian, Y increases upward
    
    // Normalize screen coordinates to [0, 1] range
    long double normalizedX = static_cast<long double>(screenX) / static_cast<long double>(m_viewportWidth);
    long double normalizedY = static_cast<long double>(screenY) / static_cast<long double>(m_viewportHeight);
    
    // Map to world coordinates (accounting for current zoom and pan)
    long double worldX = m_currentXMin + normalizedX * (m_currentXMax - m_currentXMin);
    
    // Y is flipped: screen Y=0 (top) maps to world Y=max (top)
    long double worldY = m_currentYMax - normalizedY * (m_currentYMax - m_currentYMin);
    
    return {worldX, worldY};
}

std::pair<int, int> CoordinateMapper::worldToScreen(long double worldX, long double worldY) const {
    // Inverse of screenToWorld transformation
    
    // Normalize world coordinates to [0, 1] range within current bounds
    long double normalizedX = (worldX - m_currentXMin) / (m_currentXMax - m_currentXMin);
    
    // Y is flipped: world Y=max (top) maps to screen Y=0 (top)
    long double normalizedY = (m_currentYMax - worldY) / (m_currentYMax - m_currentYMin);
    
    // Map to screen pixel coordinates
    int screenX = static_cast<int>(std::round(normalizedX * m_viewportWidth));
    int screenY = static_cast<int>(std::round(normalizedY * m_viewportHeight));
    
    return {screenX, screenY};
}

void CoordinateMapper::calculateViewMatrix(float* matrix) const {
    // Generate orthographic projection matrix that maps world coordinates to NDC [-1, +1]
    // Matrix is in column-major order (OpenGL standard)
    
    long double left = m_currentXMin;
    long double right = m_currentXMax;
    long double bottom = m_currentYMin;
    long double top = m_currentYMax;
    
    // Orthographic projection matrix:
    // | 2/(R-L)    0          0         -(R+L)/(R-L) |
    // | 0          2/(T-B)    0         -(T+B)/(T-B) |
    // | 0          0         -1          0           |
    // | 0          0          0          1           |
    
    // Column 0
    matrix[0] = static_cast<float>(2.0 / (right - left));
    matrix[1] = 0.0f;
    matrix[2] = 0.0f;
    matrix[3] = 0.0f;
    
    // Column 1
    matrix[4] = 0.0f;
    matrix[5] = static_cast<float>(2.0 / (top - bottom));
    matrix[6] = 0.0f;
    matrix[7] = 0.0f;
    
    // Column 2
    matrix[8] = 0.0f;
    matrix[9] = 0.0f;
    matrix[10] = -1.0f;
    matrix[11] = 0.0f;
    
    // Column 3 (translation)
    matrix[12] = static_cast<float>(-(right + left) / (right - left));
    matrix[13] = static_cast<float>(-(top + bottom) / (top - bottom));
    matrix[14] = 0.0f;
    matrix[15] = 1.0f;
}

bool CoordinateMapper::validateBounds(long double xMin, long double xMax, long double yMin, long double yMax) const {
    // Bounds are valid if min < max for both axes
    return (xMin < xMax) && (yMin < yMax);
}

void CoordinateMapper::setZoom(long double zoomLevel) {
    // Clamp zoom level to valid range
    m_zoomLevel = std::clamp(zoomLevel, m_minZoomLevel, m_maxZoomLevel);
    
    // Recalculate view bounds with new zoom
    updateCurrentBounds();
}

void CoordinateMapper::setPan(long double panX, long double panY) {
    m_panX = panX;
    m_panY = panY;
    
    // Recalculate view bounds with new pan (constraints applied in updateCurrentBounds)
    updateCurrentBounds();
}

void CoordinateMapper::reset() {
    m_zoomLevel = 1.0;
    m_panX = 0.0;
    m_panY = 0.0;
    updateCurrentBounds();
}

void CoordinateMapper::setViewportSize(int width, int height) {
    m_viewportWidth = width;
    m_viewportHeight = height;
    
    // Recalculate bounds to maintain aspect ratio or coordinate system
    updateCurrentBounds();
}

long double CoordinateMapper::getZoomLevel() const {
    return m_zoomLevel;
}

void CoordinateMapper::getCurrentBounds(long double& xMin, long double& xMax, long double& yMin, long double& yMax) const {
    xMin = m_currentXMin;
    xMax = m_currentXMax;
    yMin = m_currentYMin;
    yMax = m_currentYMax;
}

void CoordinateMapper::updateCurrentBounds() {
    // Calculate initial center point
    long double initialCenterX = (m_initialXMin + m_initialXMax) / 2.0;
    long double initialCenterY = (m_initialYMin + m_initialYMax) / 2.0;
    
    // Calculate initial ranges
    long double initialRangeX = m_initialXMax - m_initialXMin;
    long double initialRangeY = m_initialYMax - m_initialYMin;
    
    // Apply zoom: at 2x zoom, visible range is halved
    long double visibleRangeX = initialRangeX / m_zoomLevel;
    long double visibleRangeY = initialRangeY / m_zoomLevel;
    
    // Calculate desired center with pan offset
    long double desiredCenterX = initialCenterX + m_panX;
    long double desiredCenterY = initialCenterY + m_panY;
    
    // Apply center constraints: keep center within initial bounds
    long double constrainedCenterX = std::clamp(desiredCenterX, m_initialXMin, m_initialXMax);
    long double constrainedCenterY = std::clamp(desiredCenterY, m_initialYMin, m_initialYMax);
    
    // Calculate current bounds from constrained center and zoomed range
    m_currentXMin = constrainedCenterX - visibleRangeX / 2.0;
    m_currentXMax = constrainedCenterX + visibleRangeX / 2.0;
    m_currentYMin = constrainedCenterY - visibleRangeY / 2.0;
    m_currentYMax = constrainedCenterY + visibleRangeY / 2.0;
    
    // Note: At high zoom levels, the viewport edges may extend beyond initial bounds
    // This is expected with center-constrained panning
}

