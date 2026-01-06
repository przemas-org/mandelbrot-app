#ifndef CONFIG_H
#define CONFIG_H

#include <string>

/**
 * @brief Downsampling filter types for supersampling antialiasing
 */
enum class DownsampleFilter {
    BOX,        ///< Box filter (simple averaging of all pixels in block)
    BILINEAR    ///< Bilinear interpolation (weighted interpolation for smoother results)
};

/**
 * @brief Application configuration structure containing all runtime parameters
 * 
 * This struct holds all configurable parameters for the Dynamic Axis Rendering
 * application, including viewport dimensions, coordinate system bounds, zoom
 * settings, and refresh timing.
 */
struct AppConfig {
    // Viewport settings
    int viewportWidth = 800;
    int viewportHeight = 800;
    
    // Coordinate system
    double initialXMin = -2.0;
    double initialXMax = 1.0;
    double initialYMin = -1.5;
    double initialYMax = 1.5;
    
    // Zoom settings
    double zoomStepFactor = 1.2;
    double minZoomLevel = 0.1;
    double maxZoomLevel = 10000000000000.0;
    
    // Refresh settings
    int refreshDelayMs = 700;
    
    // Supersampling antialiasing settings
    int supersamplingFactor = 2;  // Supersampling factor (1=disabled, 2=2x, 4=4x)
    DownsampleFilter supersamplingFilter = DownsampleFilter::BILINEAR;  // Downsampling filter type
    
    /**
     * @brief Factory method to create configuration with default values
     * @return AppConfig instance with all default values set
     */
    static AppConfig createDefault();
    
    /**
     * @brief Validates all configuration parameters
     * @param errorMessage Output parameter containing error description if validation fails
     * @return true if configuration is valid, false otherwise
     */
    bool validate(std::string& errorMessage) const;
    
    /**
     * @brief Prints error message to stderr with consistent formatting
     * @param message Error message to print
     */
    static void printErrorToStderr(const std::string& message);
};

#endif // CONFIG_H


