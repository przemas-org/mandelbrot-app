#include "viewport_state.h"
#include "../config.h"
#include <algorithm>
#include <cmath>

ViewportState::ViewportState(const AppConfig& config)
    : m_initialXMin(config.initialXMin)
    , m_initialXMax(config.initialXMax)
    , m_initialYMin(config.initialYMin)
    , m_initialYMax(config.initialYMax)
    , m_minZoomLevel(config.minZoomLevel)
    , m_maxZoomLevel(config.maxZoomLevel)
    , m_zoomLevel(1.0)
    , m_panOffsetX(0.0)
    , m_panOffsetY(0.0)
    , m_interactionMode(InteractionMode::IDLE)
    , m_currentXMin(config.initialXMin)
    , m_currentXMax(config.initialXMax)
    , m_currentYMin(config.initialYMin)
    , m_currentYMax(config.initialYMax)
{
    // Initialize with default state (zoom=1.0, no pan)
    updateCurrentBounds();
}

void ViewportState::applyZoom(double factor, double centerX, double centerY) {
    std::lock_guard<std::mutex> lock(m_stateMutex);
    
    // Calculate new zoom level
    double newZoomLevel = m_zoomLevel * factor;
    
    // Clamp to valid range
    newZoomLevel = std::clamp(newZoomLevel, m_minZoomLevel, m_maxZoomLevel);
    
    // Calculate current viewport center before zoom
    double currentCenterX = (m_currentXMin + m_currentXMax) / 2.0;
    double currentCenterY = (m_currentYMin + m_currentYMax) / 2.0;
    
    // Calculate offset from viewport center to zoom center
    double offsetX = centerX - currentCenterX;
    double offsetY = centerY - currentCenterY;
    
    // Apply zoom
    double oldZoom = m_zoomLevel;
    m_zoomLevel = newZoomLevel;
    
    // Adjust pan offset to keep zoom center point fixed
    // The zoom center point should remain at the same position
    // When zooming in, we need to adjust the pan to compensate
    if (oldZoom != newZoomLevel) {
        // Calculate how much the viewport range changed
        double zoomRatio = oldZoom / newZoomLevel;
        
        // Adjust pan offset to keep the zoom center point stationary
        // The center point moves relative to the viewport center during zoom
        m_panOffsetX += offsetX * (1.0 - zoomRatio);
        m_panOffsetY += offsetY * (1.0 - zoomRatio);
    }
    
    // Recalculate bounds with new zoom and adjusted pan
    updateCurrentBounds();
}

void ViewportState::applyPan(double deltaX, double deltaY) {
    std::lock_guard<std::mutex> lock(m_stateMutex);
    
    // Update pan offset
    m_panOffsetX += deltaX;
    m_panOffsetY += deltaY;
    
    // Recalculate bounds with constraints applied
    updateCurrentBounds();
}

void ViewportState::reset() {
    std::lock_guard<std::mutex> lock(m_stateMutex);
    
    // Reset to initial state
    m_zoomLevel = 1.0;
    m_panOffsetX = 0.0;
    m_panOffsetY = 0.0;
    m_interactionMode = InteractionMode::IDLE;
    
    // Recalculate bounds (should match initial bounds)
    updateCurrentBounds();
}

void ViewportState::getCurrentBounds(double& xMin, double& xMax, double& yMin, double& yMax) const {
    std::lock_guard<std::mutex> lock(m_stateMutex);
    
    xMin = m_currentXMin;
    xMax = m_currentXMax;
    yMin = m_currentYMin;
    yMax = m_currentYMax;
}

double ViewportState::getZoomLevel() const {
    std::lock_guard<std::mutex> lock(m_stateMutex);
    return m_zoomLevel;
}

InteractionMode ViewportState::getInteractionMode() const {
    std::lock_guard<std::mutex> lock(m_stateMutex);
    return m_interactionMode;
}

void ViewportState::setInteractionMode(InteractionMode mode) {
    std::lock_guard<std::mutex> lock(m_stateMutex);
    m_interactionMode = mode;
}

void ViewportState::getPanOffset(double& panX, double& panY) const {
    std::lock_guard<std::mutex> lock(m_stateMutex);
    panX = m_panOffsetX;
    panY = m_panOffsetY;
}

void ViewportState::updateCurrentBounds() {
    // Note: This method assumes the caller already holds the mutex lock
    
    // Calculate initial center point
    double initialCenterX = (m_initialXMin + m_initialXMax) / 2.0;
    double initialCenterY = (m_initialYMin + m_initialYMax) / 2.0;
    
    // Calculate initial ranges
    double initialRangeX = m_initialXMax - m_initialXMin;
    double initialRangeY = m_initialYMax - m_initialYMin;
    
    // Apply zoom: at 2x zoom, visible range is halved
    double visibleRangeX = initialRangeX / m_zoomLevel;
    double visibleRangeY = initialRangeY / m_zoomLevel;
    
    // Calculate desired center with pan offset
    double desiredCenterX = initialCenterX + m_panOffsetX;
    double desiredCenterY = initialCenterY + m_panOffsetY;
    
    // Apply center constraints: keep center within initial bounds
    double constrainedCenterX = std::clamp(desiredCenterX, m_initialXMin, m_initialXMax);
    double constrainedCenterY = std::clamp(desiredCenterY, m_initialYMin, m_initialYMax);
    
    // Calculate current bounds from constrained center and zoomed range
    m_currentXMin = constrainedCenterX - visibleRangeX / 2.0;
    m_currentXMax = constrainedCenterX + visibleRangeX / 2.0;
    m_currentYMin = constrainedCenterY - visibleRangeY / 2.0;
    m_currentYMax = constrainedCenterY + visibleRangeY / 2.0;
    
    // Note: At high zoom levels, the viewport edges may extend beyond initial bounds
    // This is expected behavior with center-constrained panning
}

