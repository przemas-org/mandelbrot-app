#include "pixel_buffer.h"
#include <QMutexLocker>
#include <stdexcept>
#include <algorithm>

// Default constructor - creates empty buffer
PixelBuffer::PixelBuffer()
    : m_data()
    , m_width(0)
    , m_height(0)
    , m_timestamp(QDateTime::currentDateTime())
    , m_mutex()
{
}

// Constructor with dimensions - allocates zero-initialized buffer
PixelBuffer::PixelBuffer(int width, int height)
    : m_data()
    , m_width(0)
    , m_height(0)
    , m_timestamp(QDateTime::currentDateTime())
    , m_mutex()
{
    QString error;
    if (!validateDimensions(width, height, width * height * 3, error)) {
        throw std::invalid_argument(error.toStdString());
    }
    
    try {
        m_data.resize(static_cast<size_t>(width) * height * 3, 0);
        m_width = width;
        m_height = height;
    } catch (const std::bad_alloc&) {
        throw;
    }
}

// Constructor with dimensions and data (copy)
PixelBuffer::PixelBuffer(int width, int height, const std::vector<std::uint8_t>& data)
    : m_data()
    , m_width(0)
    , m_height(0)
    , m_timestamp(QDateTime::currentDateTime())
    , m_mutex()
{
    QString error;
    if (!validateDimensions(width, height, data.size(), error)) {
        throw std::invalid_argument(error.toStdString());
    }
    
    try {
        m_data = data;
        m_width = width;
        m_height = height;
    } catch (const std::bad_alloc&) {
        throw;
    }
}

// Constructor with dimensions and data (move)
PixelBuffer::PixelBuffer(int width, int height, std::vector<std::uint8_t>&& data)
    : m_data()
    , m_width(0)
    , m_height(0)
    , m_timestamp(QDateTime::currentDateTime())
    , m_mutex()
{
    QString error;
    if (!validateDimensions(width, height, data.size(), error)) {
        throw std::invalid_argument(error.toStdString());
    }
    
    m_data = std::move(data);
    m_width = width;
    m_height = height;
}

// Copy constructor (thread-safe)
PixelBuffer::PixelBuffer(const PixelBuffer& other)
    : m_data()
    , m_width(0)
    , m_height(0)
    , m_timestamp()
    , m_mutex()
{
    QMutexLocker locker(&other.m_mutex);
    m_data = other.m_data;
    m_width = other.m_width;
    m_height = other.m_height;
    m_timestamp = other.m_timestamp;
}

// Move constructor (thread-safe)
PixelBuffer::PixelBuffer(PixelBuffer&& other) noexcept
    : m_data()
    , m_width(0)
    , m_height(0)
    , m_timestamp()
    , m_mutex()
{
    QMutexLocker locker(&other.m_mutex);
    m_data = std::move(other.m_data);
    m_width = other.m_width;
    m_height = other.m_height;
    m_timestamp = other.m_timestamp;
    
    // Reset other to empty state
    other.m_width = 0;
    other.m_height = 0;
}

// Copy assignment operator (thread-safe)
PixelBuffer& PixelBuffer::operator=(const PixelBuffer& other)
{
    if (this == &other) {
        return *this;
    }
    
    // Lock both mutexes in consistent order to avoid deadlock
    // Always lock the one with lower address first
    QMutex* first = &m_mutex < &other.m_mutex ? &m_mutex : &other.m_mutex;
    QMutex* second = &m_mutex < &other.m_mutex ? &other.m_mutex : &m_mutex;
    
    QMutexLocker locker1(first);
    QMutexLocker locker2(second);
    
    m_data = other.m_data;
    m_width = other.m_width;
    m_height = other.m_height;
    m_timestamp = other.m_timestamp;
    
    return *this;
}

// Move assignment operator (thread-safe)
PixelBuffer& PixelBuffer::operator=(PixelBuffer&& other) noexcept
{
    if (this == &other) {
        return *this;
    }
    
    // Lock both mutexes in consistent order to avoid deadlock
    QMutex* first = &m_mutex < &other.m_mutex ? &m_mutex : &other.m_mutex;
    QMutex* second = &m_mutex < &other.m_mutex ? &other.m_mutex : &m_mutex;
    
    QMutexLocker locker1(first);
    QMutexLocker locker2(second);
    
    m_data = std::move(other.m_data);
    m_width = other.m_width;
    m_height = other.m_height;
    m_timestamp = other.m_timestamp;
    
    // Reset other to empty state
    other.m_width = 0;
    other.m_height = 0;
    
    return *this;
}

// Thread-safe data replacement (copy)
bool PixelBuffer::setData(int width, int height, const std::vector<std::uint8_t>& data, QString& error)
{
    QString validationError;
    if (!validateDimensions(width, height, data.size(), validationError)) {
        error = validationError;
        return false;
    }
    
    QMutexLocker locker(&m_mutex);
    
    try {
        m_data = data;
        m_width = width;
        m_height = height;
        m_timestamp = QDateTime::currentDateTime();
        return true;
    } catch (const std::bad_alloc&) {
        error = QString("Memory allocation failed for buffer of size %1×%2")
                    .arg(width).arg(height);
        return false;
    }
}

// Thread-safe data replacement (move)
bool PixelBuffer::setData(int width, int height, std::vector<std::uint8_t>&& data, QString& error)
{
    QString validationError;
    if (!validateDimensions(width, height, data.size(), validationError)) {
        error = validationError;
        return false;
    }
    
    QMutexLocker locker(&m_mutex);
    
    m_data = std::move(data);
    m_width = width;
    m_height = height;
    m_timestamp = QDateTime::currentDateTime();
    return true;
}

// Get copy of pixel data (thread-safe)
std::vector<std::uint8_t> PixelBuffer::getData() const
{
    QMutexLocker locker(&m_mutex);
    return m_data;
}

// Get buffer width (thread-safe)
int PixelBuffer::getWidth() const
{
    QMutexLocker locker(&m_mutex);
    return m_width;
}

// Get buffer height (thread-safe)
int PixelBuffer::getHeight() const
{
    QMutexLocker locker(&m_mutex);
    return m_height;
}

// Get timestamp of last data update (thread-safe)
QDateTime PixelBuffer::getTimestamp() const
{
    QMutexLocker locker(&m_mutex);
    return m_timestamp;
}

// Validate buffer consistency
bool PixelBuffer::validate(QString& error) const
{
    QMutexLocker locker(&m_mutex);
    return validateDimensions(m_width, m_height, m_data.size(), error);
}

// Get total memory usage in bytes
size_t PixelBuffer::getByteSize() const
{
    QMutexLocker locker(&m_mutex);
    return m_data.size();
}

// Internal validation helper
bool PixelBuffer::validateDimensions(int width, int height, size_t dataSize, QString& error)
{
    // Allow empty buffers (0×0)
    if (width == 0 && height == 0) {
        if (dataSize != 0) {
            error = QString("Empty buffer (0×0) must have empty data (got %1 bytes)")
                        .arg(dataSize);
            return false;
        }
        return true;
    }
    
    // Check for negative dimensions
    if (width < 0) {
        error = QString("Width must be non-negative (got %1)").arg(width);
        return false;
    }
    
    if (height < 0) {
        error = QString("Height must be non-negative (got %1)").arg(height);
        return false;
    }
    
    // Check for zero dimension (one zero but not both)
    if (width == 0 || height == 0) {
        error = QString("Width and height must both be zero or both be positive (got %1×%2)")
                    .arg(width).arg(height);
        return false;
    }
    
    // Check maximum dimensions
    if (width > MAX_DIMENSION) {
        error = QString("Width exceeds maximum allowed (%1 > %2)")
                    .arg(width).arg(MAX_DIMENSION);
        return false;
    }
    
    if (height > MAX_DIMENSION) {
        error = QString("Height exceeds maximum allowed (%1 > %2)")
                    .arg(height).arg(MAX_DIMENSION);
        return false;
    }
    
    // Check data size matches dimensions
    const size_t expectedSize = static_cast<size_t>(width) * height * 3;
    if (dataSize != expectedSize) {
        error = QString("Data size mismatch: expected %1 bytes for %2×%3 buffer, got %4 bytes")
                    .arg(expectedSize).arg(width).arg(height).arg(dataSize);
        return false;
    }
    
    return true;
}

