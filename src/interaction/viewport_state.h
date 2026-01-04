#ifndef VIEWPORT_STATE_H
#define VIEWPORT_STATE_H

#include <mutex>

// Forward declaration
struct AppConfig;

/**
 * @brief Interaction mode enumeration for viewport state tracking
 * 
 * Tracks the current user interaction mode to coordinate between event handlers,
 * refresh timers, and worker threads.
 */
enum class InteractionMode {
    IDLE,      ///< No active interaction
    ZOOMING,   ///< User is zooming (mouse wheel)
    PANNING    ///< User is panning (mouse drag)
};

/**
 * @brief Thread-safe viewport state container tracking zoom, pan, and interaction mode
 * 
 * This class serves as the central state management system for viewport configuration
 * and user interactions. It maintains the current coordinate bounds, zoom level, pan
 * offset, and interaction mode with thread-safe access for concurrent use by UI and
 * worker threads.
 * 
 * Requirements (DAR-8):
 * - Store current world coordinate bounds and transformation state
 * - Track zoom level (1.0 = default, range [0.1, 10000.0])
 * - Track pan offset in world coordinates
 * - Track interaction mode (IDLE, ZOOMING, PANNING)
 * - Zoom centered on arbitrary point with center preservation
 * - Center-constrained panning (viewport center stays within initial bounds)
 * - Thread-safe concurrent access using mutex
 * - Reset to initial configuration
 * 
 * Mathematical Model:
 * - Zoom: visibleRange = initialRange / zoomLevel
 * - Pan: viewportCenter = clamp(initialCenter + panOffset, initialMin, initialMax)
 * - Bounds: [center - range/2, center + range/2]
 */
class ViewportState {
public:
    /**
     * @brief Constructor initializing state from application configuration
     * @param config Application configuration containing initial bounds and zoom limits
     * 
     * Initializes viewport state with:
     * - Initial coordinate bounds from config
     * - Zoom level = 1.0 (no magnification)
     * - Pan offset = (0.0, 0.0) (no panning)
     * - Interaction mode = IDLE
     * - Zoom limits from config (default: [0.1, 10000.0])
     */
    explicit ViewportState(const AppConfig& config);
    
    /**
     * @brief Apply zoom transformation centered on a specific world point
     * @param factor Zoom multiplier (>1.0 = zoom in, <1.0 = zoom out)
     * @param centerX World X coordinate of zoom center point
     * @param centerY World Y coordinate of zoom center point
     * 
     * Applies zoom while preserving the specified center point. The point at
     * (centerX, centerY) remains at the same position after zoom. New zoom level
     * is clamped to configured limits [minZoomLevel, maxZoomLevel].
     * 
     * Thread-safe: Uses mutex lock for state modification.
     */
    void applyZoom(long double factor, long double centerX, long double centerY);
    
    /**
     * @brief Apply pan transformation with boundary constraints
     * @param deltaX Pan offset in world X coordinates
     * @param deltaY Pan offset in world Y coordinates
     * 
     * Applies pan offset to viewport center with center-constrained boundaries.
     * The viewport center is clamped to stay within initial coordinate bounds,
     * though edges may extend beyond at high zoom levels.
     * 
     * Thread-safe: Uses mutex lock for state modification.
     */
    void applyPan(long double deltaX, long double deltaY);
    
    /**
     * @brief Reset viewport to initial configuration
     * 
     * Restores state to initial values:
     * - Zoom level = 1.0
     * - Pan offset = (0.0, 0.0)
     * - Bounds = initial bounds from config
     * - Interaction mode = IDLE
     * 
     * Thread-safe: Uses mutex lock for state modification.
     */
    void reset();
    
    /**
     * @brief Get current visible coordinate bounds
     * @param xMin Output: minimum X coordinate of visible area
     * @param xMax Output: maximum X coordinate of visible area
     * @param yMin Output: minimum Y coordinate of visible area
     * @param yMax Output: maximum Y coordinate of visible area
     * 
     * Returns the current calculated bounds accounting for zoom and pan.
     * Thread-safe: Uses mutex lock for state access.
     */
    void getCurrentBounds(long double& xMin, long double& xMax, long double& yMin, long double& yMax) const;
    
    /**
     * @brief Get current zoom level
     * @return Current zoom factor (1.0 = default, 2.0 = 2× magnification)
     * 
     * Thread-safe: Uses mutex lock for state access.
     */
    long double getZoomLevel() const;
    
    /**
     * @brief Get current interaction mode
     * @return Current interaction mode (IDLE, ZOOMING, or PANNING)
     * 
     * Thread-safe: Uses mutex lock for state access.
     */
    InteractionMode getInteractionMode() const;
    
    /**
     * @brief Set interaction mode
     * @param mode New interaction mode to set
     * 
     * Used by event handlers to track current user interaction state.
     * Thread-safe: Uses mutex lock for state modification.
     */
    void setInteractionMode(InteractionMode mode);
    
    /**
     * @brief Get current pan offset
     * @param panX Output: pan offset in X direction (world coordinates)
     * @param panY Output: pan offset in Y direction (world coordinates)
     * 
     * Thread-safe: Uses mutex lock for state access.
     */
    void getPanOffset(long double& panX, long double& panY) const;

private:
    /**
     * @brief Recalculate current bounds from zoom, pan, and constraints
     * 
     * Internal helper that updates m_currentXMin/Max and m_currentYMin/Max
     * based on current zoom level, pan offset, and boundary constraints.
     * 
     * Algorithm:
     * 1. Calculate visible range from zoom: range = initialRange / zoomLevel
     * 2. Calculate desired center: desiredCenter = initialCenter + panOffset
     * 3. Apply constraints: center = clamp(desiredCenter, initialMin, initialMax)
     * 4. Calculate bounds: [center - range/2, center + range/2]
     * 
     * Note: Not thread-safe by itself, assumes caller holds mutex lock.
     */
    void updateCurrentBounds();
    
    // Initial configuration (immutable after construction)
    long double m_initialXMin;
    long double m_initialXMax;
    long double m_initialYMin;
    long double m_initialYMax;
    
    // Zoom limits (from AppConfig)
    long double m_minZoomLevel;
    long double m_maxZoomLevel;
    
    // Current state (mutable)
    long double m_zoomLevel;        ///< Current zoom factor (1.0 = default)
    long double m_panOffsetX;       ///< Pan offset in X (world coordinates)
    long double m_panOffsetY;       ///< Pan offset in Y (world coordinates)
    InteractionMode m_interactionMode;  ///< Current interaction state
    
    // Calculated current bounds (updated by updateCurrentBounds)
    long double m_currentXMin;
    long double m_currentXMax;
    long double m_currentYMin;
    long double m_currentYMax;
    
    // Thread safety
    mutable std::mutex m_stateMutex;  ///< Protects all mutable state
};

#endif // VIEWPORT_STATE_H

