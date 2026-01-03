#ifndef PIXEL_BUFFER_H
#define PIXEL_BUFFER_H

#include <vector>
#include <cstdint>
#include <QMutex>
#include <QDateTime>
#include <QString>

/**
 * @brief Thread-safe container for RGB pixel data
 * 
 * This class stores RGB pixel data as a contiguous array of std::uint8_t values,
 * with 3 bytes per pixel (RGB triplets). It provides thread-safe access
 * for sharing pixel data between rendering and worker threads.
 * 
 * Thread Safety:
 * - All public methods are thread-safe via internal QMutex
 * - Const getters return copies to prevent data races
 * - Multiple concurrent readers and writers are supported
 * 
 * Memory Layout:
 * - Pixels stored row-major order: [R,G,B, R,G,B, ...]
 * - Pixel at (x,y): data[(y * width + x) * 3 + {0,1,2}]
 * - Maximum buffer size: 8192×8192 pixels (~192MB)
 */
class PixelBuffer {
public:
    /**
     * @brief Default constructor - creates empty buffer (0×0)
     */
    PixelBuffer();
    
    /**
     * @brief Constructor with dimensions - allocates zero-initialized buffer
     * @param width Buffer width in pixels (must be positive)
     * @param height Buffer height in pixels (must be positive)
     * @throws std::invalid_argument if dimensions are invalid
     * @throws std::bad_alloc if allocation fails
     */
    PixelBuffer(int width, int height);
    
    /**
     * @brief Constructor with dimensions and data - validates and copies data
     * @param width Buffer width in pixels (must be positive)
     * @param height Buffer height in pixels (must be positive)
     * @param data RGB pixel data vector (size must equal width * height * 3)
     * @throws std::invalid_argument if dimensions or data size are invalid
     * @throws std::bad_alloc if allocation fails
     */
    PixelBuffer(int width, int height, const std::vector<std::uint8_t>& data);
    
    /**
     * @brief Constructor with dimensions and moved data
     * @param width Buffer width in pixels (must be positive)
     * @param height Buffer height in pixels (must be positive)
     * @param data RGB pixel data vector to move (size must equal width * height * 3)
     * @throws std::invalid_argument if dimensions or data size are invalid
     */
    PixelBuffer(int width, int height, std::vector<std::uint8_t>&& data);
    
    /**
     * @brief Copy constructor (thread-safe)
     */
    PixelBuffer(const PixelBuffer& other);
    
    /**
     * @brief Move constructor (thread-safe)
     */
    PixelBuffer(PixelBuffer&& other) noexcept;
    
    /**
     * @brief Copy assignment operator (thread-safe)
     */
    PixelBuffer& operator=(const PixelBuffer& other);
    
    /**
     * @brief Move assignment operator (thread-safe)
     */
    PixelBuffer& operator=(PixelBuffer&& other) noexcept;
    
    /**
     * @brief Destructor
     */
    ~PixelBuffer() = default;
    
    /**
     * @brief Thread-safe data replacement with validation
     * @param width New buffer width in pixels
     * @param height New buffer height in pixels
     * @param data New RGB pixel data (copied)
     * @param error Output parameter containing error description if validation fails
     * @return true if data was set successfully, false otherwise
     */
    bool setData(int width, int height, const std::vector<std::uint8_t>& data, QString& error);
    
    /**
     * @brief Thread-safe data replacement with moved data
     * @param width New buffer width in pixels
     * @param height New buffer height in pixels
     * @param data New RGB pixel data (moved)
     * @param error Output parameter containing error description if validation fails
     * @return true if data was set successfully, false otherwise
     */
    bool setData(int width, int height, std::vector<std::uint8_t>&& data, QString& error);
    
    /**
     * @brief Get copy of pixel data (thread-safe)
     * @return Copy of the RGB pixel data vector
     */
    std::vector<std::uint8_t> getData() const;
    
    /**
     * @brief Get buffer width (thread-safe)
     * @return Width in pixels
     */
    int getWidth() const;
    
    /**
     * @brief Get buffer height (thread-safe)
     * @return Height in pixels
     */
    int getHeight() const;
    
    /**
     * @brief Get timestamp of last data update (thread-safe)
     * @return QDateTime of last setData call or construction
     */
    QDateTime getTimestamp() const;
    
    /**
     * @brief Validate buffer consistency
     * @param error Output parameter containing error description if validation fails
     * @return true if buffer is valid, false otherwise
     */
    bool validate(QString& error) const;
    
    /**
     * @brief Get total memory usage in bytes
     * @return Size of pixel data in bytes
     */
    size_t getByteSize() const;
    
    /**
     * @brief Maximum allowed dimension for width or height
     */
    static constexpr int MAX_DIMENSION = 8192;

private:
    std::vector<std::uint8_t> m_data;
    int m_width;
    int m_height;
    QDateTime m_timestamp;
    mutable QMutex m_mutex;
    
    /**
     * @brief Internal validation helper (assumes mutex is locked)
     * @param width Width to validate
     * @param height Height to validate
     * @param dataSize Size of data vector to validate
     * @param error Output parameter for error message
     * @return true if valid, false otherwise
     */
    static bool validateDimensions(int width, int height, size_t dataSize, QString& error);
};

#endif // PIXEL_BUFFER_H

