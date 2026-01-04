#include "mock_data_provider.h"
#include <QMutexLocker>
#include <iostream>
#include <cmath>
#include <thread>
#include <chrono>
#include <functional>

// Constructor
MockDataProvider::MockDataProvider(int minDelayMs, int maxDelayMs)
    : m_minDelayMs(minDelayMs)
    , m_maxDelayMs(maxDelayMs)
    , m_mutex()
    , m_randomGenerator(std::random_device{}())
{
}

// Generate data implementation
std::unique_ptr<PixelBuffer> MockDataProvider::generateData(
    long double xMin, long double xMax,
    long double yMin, long double yMax,
    int width, int height
)
{
    // Validate dimensions
    if (width <= 0 || height <= 0) {
        std::cerr << "MockDataProvider Error: Invalid dimensions " 
                  << width << "×" << height << " (must be positive)" << std::endl;
        return nullptr;
    }
    
    if (width > PixelBuffer::MAX_DIMENSION || height > PixelBuffer::MAX_DIMENSION) {
        std::cerr << "MockDataProvider Error: Dimensions " << width << "×" << height 
                  << " exceed maximum allowed (" << PixelBuffer::MAX_DIMENSION << ")" << std::endl;
        return nullptr;
    }
    
    // Validate coordinate bounds
    if (xMin >= xMax || yMin >= yMax) {
        std::cerr << "MockDataProvider Error: Invalid coordinate bounds: "
                  << "X[" << xMin << ", " << xMax << "] Y[" << yMin << ", " << yMax << "]" << std::endl;
        return nullptr;
    }
    
    // Select pattern based on coordinate bounds
    size_t patternSelector = hashCoordinates(xMin, xMax, yMin, yMax);
    
    // Generate pixel data
    std::vector<std::uint8_t> data;
    try {
        switch (patternSelector % 3) {
            case 0:
                data = generateGradient(xMin, xMax, yMin, yMax, width, height);
                break;
            case 1:
                data = generateCheckerboard(xMin, xMax, yMin, yMax, width, height);
                break;
            case 2:
                data = generateCoordinateBased(xMin, xMax, yMin, yMax, width, height);
                break;
        }
    } catch (const std::bad_alloc& e) {
        std::cerr << "MockDataProvider Error: Memory allocation failed for " 
                  << width << "×" << height << " buffer: " << e.what() << std::endl;
        return nullptr;
    } catch (const std::exception& e) {
        std::cerr << "MockDataProvider Error: Pattern generation failed: " 
                  << e.what() << std::endl;
        return nullptr;
    }
    
    // Simulate processing delay
    simulateDelay();
    
    // Create and return PixelBuffer
    try {
        return std::make_unique<PixelBuffer>(width, height, std::move(data));
    } catch (const std::invalid_argument& e) {
        std::cerr << "MockDataProvider Error: PixelBuffer creation failed (invalid argument): " 
                  << e.what() << std::endl;
        return nullptr;
    } catch (const std::bad_alloc& e) {
        std::cerr << "MockDataProvider Error: PixelBuffer creation failed (allocation): " 
                  << e.what() << std::endl;
        return nullptr;
    } catch (const std::exception& e) {
        std::cerr << "MockDataProvider Error: PixelBuffer creation failed: " 
                  << e.what() << std::endl;
        return nullptr;
    }
}

// Hash coordinate bounds
size_t MockDataProvider::hashCoordinates(long double xMin, long double xMax, long double yMin, long double yMax) const
{
    // Use std::hash to combine coordinate values
    std::hash<long double> hasher;
    size_t hash = 0;
    
    // Combine hashes using boost-style hash_combine
    auto hash_combine = [](size_t& seed, size_t value) {
        seed ^= value + 0x9e3779b9 + (seed << 6) + (seed >> 2);
    };
    
    hash_combine(hash, hasher(xMin));
    hash_combine(hash, hasher(xMax));
    hash_combine(hash, hasher(yMin));
    hash_combine(hash, hasher(yMax));
    
    return hash;
}

// Generate gradient pattern
std::vector<std::uint8_t> MockDataProvider::generateGradient(
    long double xMin, long double xMax, long double yMin, long double yMax,
    int width, int height
) const
{
    std::vector<std::uint8_t> data;
    data.reserve(static_cast<size_t>(width) * height * 3);
    
    long double xRange = xMax - xMin;
    long double yRange = yMax - yMin;
    
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            // Normalize coordinates to [0, 1]
            long double normX = static_cast<long double>(x) / (width - 1);
            long double normY = static_cast<long double>(y) / (height - 1);
            
            // Create gradient pattern
            // R: horizontal gradient influenced by coordinate range
            std::uint8_t r = static_cast<std::uint8_t>(normX * 255.0);
            
            // G: vertical gradient influenced by coordinate range
            std::uint8_t g = static_cast<std::uint8_t>(normY * 255.0);
            
            // B: diagonal gradient influenced by coordinate bounds
            long double diagNorm = (normX + normY) / 2.0;
            std::uint8_t b = static_cast<std::uint8_t>(diagNorm * 255.0);
            
            // Modulate by coordinate range to make different bounds visually distinct
            long double rangeFactor = std::fmod(xRange * yRange, 1.0);
            b = static_cast<std::uint8_t>(b * (0.5 + 0.5 * rangeFactor));
            
            data.push_back(r);
            data.push_back(g);
            data.push_back(b);
        }
    }
    
    return data;
}

// Generate checkerboard pattern
std::vector<std::uint8_t> MockDataProvider::generateCheckerboard(
    long double xMin, long double xMax, long double yMin, long double yMax,
    int width, int height
) const
{
    std::vector<std::uint8_t> data;
    data.reserve(static_cast<size_t>(width) * height * 3);
    
    long double xRange = xMax - xMin;
    long double yRange = yMax - yMin;
    
    // Calculate grid cell size in world coordinates
    // Use coordinate range to determine grid density (zoom-dependent)
    long double gridSizeX = xRange / 8.0; // 8 cells across X range
    long double gridSizeY = yRange / 8.0; // 8 cells across Y range
    
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            // Map pixel to world coordinates
            long double worldX = xMin + (static_cast<long double>(x) / (width - 1)) * xRange;
            long double worldY = yMin + (static_cast<long double>(y) / (height - 1)) * yRange;
            
            // Determine grid cell
            int cellX = static_cast<int>(std::floor(worldX / gridSizeX));
            int cellY = static_cast<int>(std::floor(worldY / gridSizeY));
            
            // Checkerboard pattern: alternate cells
            bool isLight = ((cellX + cellY) % 2) == 0;
            
            // Generate colors based on coordinate position
            std::uint8_t baseColor = static_cast<std::uint8_t>((std::abs(cellX) + std::abs(cellY)) % 256);
            
            if (isLight) {
                data.push_back(200 + (baseColor % 56)); // R: light
                data.push_back(150 + (baseColor % 106)); // G: medium
                data.push_back(100 + (baseColor % 156)); // B: varied
            } else {
                data.push_back(0 + (baseColor % 100)); // R: dark
                data.push_back(50 + (baseColor % 100)); // G: dark
                data.push_back(100 + (baseColor % 100)); // B: dark
            }
        }
    }
    
    return data;
}

// Generate coordinate-based pattern
std::vector<std::uint8_t> MockDataProvider::generateCoordinateBased(
    long double xMin, long double xMax, long double yMin, long double yMax,
    int width, int height
) const
{
    std::vector<std::uint8_t> data;
    data.reserve(static_cast<size_t>(width) * height * 3);
    
    long double xRange = xMax - xMin;
    long double yRange = yMax - yMin;
    
    // Use coordinate bounds to generate a base pattern value
    size_t boundsHash = hashCoordinates(xMin, xMax, yMin, yMax);
    std::uint8_t blueBase = static_cast<std::uint8_t>(boundsHash % 256);
    
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            // Map pixel to world coordinates
            long double worldX = xMin + (static_cast<long double>(x) / (width - 1)) * xRange;
            long double worldY = yMin + (static_cast<long double>(y) / (height - 1)) * yRange;
            
            // R: encode X position
            long double normX = (worldX - xMin) / xRange;
            std::uint8_t r = static_cast<std::uint8_t>(normX * 255.0);
            
            // G: encode Y position
            long double normY = (worldY - yMin) / yRange;
            std::uint8_t g = static_cast<std::uint8_t>(normY * 255.0);
            
            // B: alternating pattern based on coordinate hash and position
            long double phase = std::sin(worldX * 10.0 / xRange) * std::cos(worldY * 10.0 / yRange);
            std::uint8_t b = static_cast<std::uint8_t>((blueBase + phase * 128.0 + 128.0) / 2.0);
            
            data.push_back(r);
            data.push_back(g);
            data.push_back(b);
        }
    }
    
    return data;
}

// Simulate processing delay
void MockDataProvider::simulateDelay()
{
    if (m_minDelayMs == 0 && m_maxDelayMs == 0) {
        return; // No delay
    }
    
    QMutexLocker locker(&m_mutex);
    
    // Generate random delay in range [minDelayMs, maxDelayMs]
    std::uniform_int_distribution<int> distribution(m_minDelayMs, m_maxDelayMs);
    int delayMs = distribution(m_randomGenerator);
    
    locker.unlock(); // Unlock before sleeping
    
    std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
}

