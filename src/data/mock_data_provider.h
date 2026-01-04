#ifndef MOCK_DATA_PROVIDER_H
#define MOCK_DATA_PROVIDER_H

#include "data_provider.h"
#include <QMutex>
#include <random>
#include <vector>
#include <cstdint>

/**
 * @brief Mock data provider generating test patterns
 * 
 * This implementation generates various test patterns (gradients, checkerboards,
 * coordinate-based colors) to visualize zoom and pan operations. The pattern
 * varies deterministically based on coordinate bounds.
 * 
 * Features:
 * - Generates visually distinct patterns for different coordinate bounds
 * - Simulates processing delay to mimic real data generation
 * - Thread-safe for concurrent calls
 * - Handles errors gracefully without crashing
 * 
 * Thread Safety:
 * - Safe for concurrent generateData() calls from multiple threads
 * - Uses mutex to protect random number generator state
 */
class MockDataProvider : public IDataProvider {
public:
    /**
     * @brief Construct MockDataProvider with configurable delay
     * 
     * @param minDelayMs Minimum simulated processing delay in milliseconds (default: 100)
     * @param maxDelayMs Maximum simulated processing delay in milliseconds (default: 500)
     * 
     * @note Set both to 0 for instant generation (useful for testing)
     * @note Actual delay will be randomly chosen in [minDelayMs, maxDelayMs] range
     */
    explicit MockDataProvider(int minDelayMs = 100, int maxDelayMs = 500);
    
    /**
     * @brief Destructor
     */
    ~MockDataProvider() override = default;
    
    /**
     * @brief Generate test pattern pixel data for specified coordinate bounds
     * 
     * @param xMin Minimum X coordinate in world space
     * @param xMax Maximum X coordinate in world space
     * @param yMin Minimum Y coordinate in world space
     * @param yMax Maximum Y coordinate in world space
     * @param width Buffer width in pixels
     * @param height Buffer height in pixels
     * @return std::unique_ptr<PixelBuffer> with generated pattern, or nullptr on failure
     * 
     * Pattern Selection:
     * - Pattern type is deterministically selected based on coordinate bounds hash
     * - Same bounds always produce the same pattern (reproducible)
     * - Different bounds produce different patterns (visually verifiable)
     * 
     * Error Handling:
     * - Returns nullptr on invalid dimensions
     * - Returns nullptr on allocation failure
     * - Logs all errors to stderr
     * - Never throws exceptions
     */
    std::unique_ptr<PixelBuffer> generateData(
        long double xMin, long double xMax,
        long double yMin, long double yMax,
        int width, int height
    ) override;

private:
    int m_minDelayMs;
    int m_maxDelayMs;
    mutable QMutex m_mutex;
    std::mt19937 m_randomGenerator;
    
    /**
     * @brief Hash coordinate bounds to select pattern type
     * @return Hash value used for pattern selection
     */
    size_t hashCoordinates(long double xMin, long double xMax, long double yMin, long double yMax) const;
    
    /**
     * @brief Generate gradient pattern
     * 
     * RGB values vary smoothly based on normalized position within coordinate bounds.
     * 
     * @param xMin, xMax, yMin, yMax Coordinate bounds
     * @param width, height Buffer dimensions
     * @return Vector of RGB pixel data (size: width * height * 3)
     * @throws std::bad_alloc on allocation failure
     */
    std::vector<std::uint8_t> generateGradient(
        long double xMin, long double xMax, long double yMin, long double yMax,
        int width, int height
    ) const;
    
    /**
     * @brief Generate checkerboard pattern
     * 
     * Alternating colored squares based on world coordinates. Grid cells
     * are determined by coordinate ranges to visualize zoom/pan.
     * 
     * @param xMin, xMax, yMin, yMax Coordinate bounds
     * @param width, height Buffer dimensions
     * @return Vector of RGB pixel data (size: width * height * 3)
     * @throws std::bad_alloc on allocation failure
     */
    std::vector<std::uint8_t> generateCheckerboard(
        long double xMin, long double xMax, long double yMin, long double yMax,
        int width, int height
    ) const;
    
    /**
     * @brief Generate coordinate-based color pattern
     * 
     * RGB channels encode position information:
     * - R: varies from 0 to 255 across xMin to xMax
     * - G: varies from 0 to 255 across yMin to yMax
     * - B: alternating pattern based on coordinate hash
     * 
     * @param xMin, xMax, yMin, yMax Coordinate bounds
     * @param width, height Buffer dimensions
     * @return Vector of RGB pixel data (size: width * height * 3)
     * @throws std::bad_alloc on allocation failure
     */
    std::vector<std::uint8_t> generateCoordinateBased(
        long double xMin, long double xMax, long double yMin, long double yMax,
        int width, int height
    ) const;
    
    /**
     * @brief Simulate processing delay
     * 
     * Sleeps for a random duration between m_minDelayMs and m_maxDelayMs.
     * Thread-safe via mutex protection of random generator.
     */
    void simulateDelay();
};

#endif // MOCK_DATA_PROVIDER_H

