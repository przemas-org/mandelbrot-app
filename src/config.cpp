#include "config.h"
#include <iostream>
#include <cmath>
#include <sstream>

AppConfig AppConfig::createDefault() {
    return AppConfig();
}

bool AppConfig::validate(std::string& errorMessage) const {
    std::ostringstream errors;
    bool isValid = true;
    
    // Validate viewport dimensions
    if (viewportWidth <= 0) {
        errors << "Viewport width must be positive (got " << viewportWidth << ")\n";
        isValid = false;
    }
    if (viewportHeight <= 0) {
        errors << "Viewport height must be positive (got " << viewportHeight << ")\n";
        isValid = false;
    }
    
    // Check for reasonable maximum dimensions (prevent excessive memory usage)
    const int MAX_VIEWPORT_DIMENSION = 8192;
    if (viewportWidth > MAX_VIEWPORT_DIMENSION) {
        errors << "Viewport width exceeds maximum allowed (" << viewportWidth 
               << " > " << MAX_VIEWPORT_DIMENSION << ")\n";
        isValid = false;
    }
    if (viewportHeight > MAX_VIEWPORT_DIMENSION) {
        errors << "Viewport height exceeds maximum allowed (" << viewportHeight 
               << " > " << MAX_VIEWPORT_DIMENSION << ")\n";
        isValid = false;
    }
    
    // Validate coordinate system bounds
    if (!std::isfinite(initialXMin) || !std::isfinite(initialXMax)) {
        errors << "Coordinate X bounds must be finite values\n";
        isValid = false;
    } else if (initialXMin >= initialXMax) {
        errors << "Coordinate bounds invalid: X_min (" << initialXMin 
               << ") must be less than X_max (" << initialXMax << ")\n";
        isValid = false;
    }
    
    if (!std::isfinite(initialYMin) || !std::isfinite(initialYMax)) {
        errors << "Coordinate Y bounds must be finite values\n";
        isValid = false;
    } else if (initialYMin >= initialYMax) {
        errors << "Coordinate bounds invalid: Y_min (" << initialYMin 
               << ") must be less than Y_max (" << initialYMax << ")\n";
        isValid = false;
    }
    
    // Validate zoom settings
    if (!std::isfinite(minZoomLevel)) {
        errors << "Minimum zoom level must be a finite value\n";
        isValid = false;
    } else if (minZoomLevel <= 0.0) {
        errors << "Minimum zoom level must be positive (got " << minZoomLevel << ")\n";
        isValid = false;
    }
    
    if (!std::isfinite(maxZoomLevel)) {
        errors << "Maximum zoom level must be a finite value\n";
        isValid = false;
    } else if (maxZoomLevel <= minZoomLevel) {
        errors << "Maximum zoom level (" << maxZoomLevel 
               << ") must be greater than minimum zoom level (" << minZoomLevel << ")\n";
        isValid = false;
    }
    
    if (!std::isfinite(zoomStepFactor)) {
        errors << "Zoom step factor must be a finite value\n";
        isValid = false;
    } else if (zoomStepFactor <= 1.0) {
        errors << "Zoom step factor must be greater than 1.0 (got " << zoomStepFactor << ")\n";
        isValid = false;
    }
    
    // Validate refresh settings
    if (refreshDelayMs <= 0) {
        errors << "Refresh delay must be positive (got " << refreshDelayMs << " ms)\n";
        isValid = false;
    }
    
    // Check for reasonable maximum delay (usability constraint)
    const int MAX_REFRESH_DELAY_MS = 60000; // 60 seconds
    if (refreshDelayMs > MAX_REFRESH_DELAY_MS) {
        errors << "Refresh delay exceeds maximum allowed (" << refreshDelayMs 
               << " > " << MAX_REFRESH_DELAY_MS << " ms)\n";
        isValid = false;
    }
    
    // Validate supersampling settings
    if (supersamplingFactor < 1) {
        errors << "Supersampling factor must be at least 1 (got " << supersamplingFactor << ")\n";
        isValid = false;
    } else if (supersamplingFactor != 1 && supersamplingFactor != 2 && supersamplingFactor != 4) {
        errors << "Supersampling factor must be 1 (disabled), 2 (2x), or 4 (4x) (got " << supersamplingFactor << ")\n";
        isValid = false;
    }
    
    // supersamplingFilter is an enum, so it's always valid
    
    errorMessage = errors.str();
    return isValid;
}

void AppConfig::printErrorToStderr(const std::string& message) {
    std::cerr << "Configuration Error: " << message << std::endl;
}


