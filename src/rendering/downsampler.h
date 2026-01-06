#ifndef DOWNSAMPLER_H
#define DOWNSAMPLER_H

#include "../data/pixel_buffer.h"
#include "../config.h"

/**
 * @brief Utility class for downsampling pixel buffers with antialiasing
 * 
 * This class provides static methods to downsample high-resolution pixel buffers
 * to lower resolutions using various filtering algorithms. Used for supersampling
 * antialiasing (SSAA) where data is rendered at high resolution and then downsampled
 * for display.
 * 
 * Supported Filters:
 * - BOX: Simple box filter that averages all pixels in each block (fastest)
 * - BILINEAR: Bilinear interpolation for smoother results (higher quality)
 * 
 * Usage Example:
 * @code
 * // Render at 2x resolution
 * PixelBuffer highRes = generateData(..., 1600, 1600);
 * 
 * // Downsample to target resolution with bilinear filter
 * PixelBuffer downsampled = Downsampler::downsample(
 *     highRes, 2, DownsampleFilter::BILINEAR
 * );
 * // Result: 800×800 buffer with antialiased edges
 * @endcode
 */
class Downsampler {
public:
    /**
     * @brief Downsample a pixel buffer by the specified factor
     * @param input Input pixel buffer (must have dimensions divisible by factor)
     * @param factor Downsampling factor (2 = half size, 4 = quarter size)
     * @param filter Filtering algorithm to use
     * @return Downsampled pixel buffer with dimensions (width/factor, height/factor)
     * @throws std::invalid_argument if factor < 1, dimensions not divisible by factor, or buffer invalid
     * 
     * The output buffer will have dimensions:
     * - Width: input.width / factor
     * - Height: input.height / factor
     * 
     * Thread Safety: This is a pure function with no shared state, safe to call from any thread
     */
    static PixelBuffer downsample(
        const PixelBuffer& input, 
        int factor,
        DownsampleFilter filter
    );

private:
    /**
     * @brief Downsample using box filter (simple averaging)
     * @param input Input pixel buffer
     * @param factor Downsampling factor
     * @return Downsampled pixel buffer
     * 
     * Algorithm:
     * For each output pixel, average all (factor × factor) input pixels
     * in the corresponding block. Fast and simple, good for most cases.
     * 
     * Example (factor=2):
     *   Input:  [R1,G1,B1] [R2,G2,B2]
     *           [R3,G3,B3] [R4,G4,B4]
     *   Output: [avg(R1-R4), avg(G1-G4), avg(B1-B4)]
     */
    static PixelBuffer downsampleBox(const PixelBuffer& input, int factor);
    
    /**
     * @brief Downsample using bilinear interpolation
     * @param input Input pixel buffer
     * @param factor Downsampling factor
     * @return Downsampled pixel buffer
     * 
     * Algorithm:
     * Uses bilinear interpolation to resample the image. Produces smoother
     * results than box filter by considering pixel positions more precisely.
     * Slightly slower but higher quality.
     */
    static PixelBuffer downsampleBilinear(const PixelBuffer& input, int factor);
    
    /**
     * @brief Clamp a value to [0, 255] range for uint8_t
     * @param value Floating-point value to clamp
     * @return Clamped value as uint8_t
     */
    static inline uint8_t clampToByte(double value) {
        if (value < 0.0) return 0;
        if (value > 255.0) return 255;
        return static_cast<uint8_t>(value + 0.5);  // Round to nearest
    }
};

#endif // DOWNSAMPLER_H

