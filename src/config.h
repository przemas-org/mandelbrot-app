#ifndef CONFIG_H
#define CONFIG_H

#include <string>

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
    long double initialXMin = -2.0;
    long double initialXMax = 1.0;
    long double initialYMin = -1.5;
    long double initialYMax = 1.5;
    
    // Zoom settings
    long double zoomStepFactor = 1.2;
    long double minZoomLevel = 0.1;
    long double maxZoomLevel = 100000000000.0;
    
    // Refresh settings
    int refreshDelayMs = 1500;
    
    // Antialiasing settings
    int msaaSamples = 4;  // Multisample anti-aliasing samples (0=disabled, 4/8/16=quality levels)
    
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


