#ifndef DATA_PROVIDER_H
#define DATA_PROVIDER_H

#include <memory>
#include "pixel_buffer.h"

/**
 * @brief Abstract interface for data generation providers
 * 
 * This interface defines the contract for pluggable data generation
 * implementations. Implementations must be thread-safe and support
 * concurrent calls to generateData().
 * 
 * Thread Safety:
 * - Implementations must be thread-safe for concurrent generateData() calls
 * - Each call should produce independent PixelBuffer instances
 * 
 * Error Handling:
 * - Return nullptr on any failure (allocation, invalid dimensions, etc.)
 * - Log errors to stderr without throwing exceptions
 * - Never crash the application
 */
class IDataProvider {
public:
    /**
     * @brief Virtual destructor for proper polymorphic cleanup
     */
    virtual ~IDataProvider() = default;
    
    /**
     * @brief Generate pixel data for specified coordinate bounds
     * 
     * @param xMin Minimum X coordinate in world space
     * @param xMax Maximum X coordinate in world space
     * @param yMin Minimum Y coordinate in world space
     * @param yMax Maximum Y coordinate in world space
     * @param width Buffer width in pixels (must be positive, <= MAX_DIMENSION)
     * @param height Buffer height in pixels (must be positive, <= MAX_DIMENSION)
     * @return std::unique_ptr<PixelBuffer> containing generated RGB data, or nullptr on failure
     * 
     * @note This method may take significant time to execute (hundreds of milliseconds)
     * @note Should be called from a background thread to avoid blocking UI
     * @note Different coordinate bounds should produce visually distinct patterns
     */
    virtual std::unique_ptr<PixelBuffer> generateData(
        long double xMin, long double xMax,
        long double yMin, long double yMax,
        int width, int height
    ) = 0;
};

#endif // DATA_PROVIDER_H

