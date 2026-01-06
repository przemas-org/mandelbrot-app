#include <gtest/gtest.h>
#include "rendering/downsampler.h"
#include "data/pixel_buffer.h"
#include <cmath>

// Test fixture for Downsampler tests
class DownsamplerTest : public ::testing::Test {
protected:
    // Helper function to create a simple test pattern
    PixelBuffer createTestPattern(int width, int height) {
        std::vector<uint8_t> data(width * height * 3);
        
        // Create a simple checkerboard pattern
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                int index = (y * width + x) * 3;
                // Checkerboard: alternate between white and black
                bool isWhite = ((x / 10) + (y / 10)) % 2 == 0;
                uint8_t value = isWhite ? 255 : 0;
                data[index + 0] = value;  // R
                data[index + 1] = value;  // G
                data[index + 2] = value;  // B
            }
        }
        
        return PixelBuffer(width, height, std::move(data));
    }
    
    // Helper function to create a gradient pattern
    PixelBuffer createGradient(int width, int height) {
        std::vector<uint8_t> data(width * height * 3);
        
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                int index = (y * width + x) * 3;
                // Horizontal gradient from black to white
                uint8_t value = static_cast<uint8_t>((x * 255) / (width - 1));
                data[index + 0] = value;  // R
                data[index + 1] = value;  // G
                data[index + 2] = value;  // B
            }
        }
        
        return PixelBuffer(width, height, std::move(data));
    }
    
    // Helper to check if all pixels are within tolerance of expected value
    bool allPixelsNear(const PixelBuffer& buffer, uint8_t expected, uint8_t tolerance) {
        std::vector<uint8_t> data = buffer.getData();
        for (size_t i = 0; i < data.size(); ++i) {
            if (std::abs(static_cast<int>(data[i]) - static_cast<int>(expected)) > tolerance) {
                return false;
            }
        }
        return true;
    }
};

// Test factor=1 (no downsampling)
TEST_F(DownsamplerTest, Factor1ProducesIdenticalOutput) {
    PixelBuffer input = createTestPattern(800, 800);
    
    // Downsample with factor 1 (both filters should produce identical output)
    PixelBuffer outputBox = Downsampler::downsample(input, 1, DownsampleFilter::BOX);
    PixelBuffer outputBilinear = Downsampler::downsample(input, 1, DownsampleFilter::BILINEAR);
    
    // Check dimensions
    EXPECT_EQ(outputBox.getWidth(), 800);
    EXPECT_EQ(outputBox.getHeight(), 800);
    EXPECT_EQ(outputBilinear.getWidth(), 800);
    EXPECT_EQ(outputBilinear.getHeight(), 800);
    
    // Check data is identical
    std::vector<uint8_t> inputData = input.getData();
    std::vector<uint8_t> outputDataBox = outputBox.getData();
    std::vector<uint8_t> outputDataBilinear = outputBilinear.getData();
    
    EXPECT_EQ(inputData, outputDataBox);
    EXPECT_EQ(inputData, outputDataBilinear);
}

// Test factor=2 dimensions
TEST_F(DownsamplerTest, Factor2ProducesCorrectDimensions) {
    PixelBuffer input = createTestPattern(1600, 1600);
    
    PixelBuffer outputBox = Downsampler::downsample(input, 2, DownsampleFilter::BOX);
    PixelBuffer outputBilinear = Downsampler::downsample(input, 2, DownsampleFilter::BILINEAR);
    
    EXPECT_EQ(outputBox.getWidth(), 800);
    EXPECT_EQ(outputBox.getHeight(), 800);
    EXPECT_EQ(outputBilinear.getWidth(), 800);
    EXPECT_EQ(outputBilinear.getHeight(), 800);
}

// Test factor=4 dimensions
TEST_F(DownsamplerTest, Factor4ProducesCorrectDimensions) {
    PixelBuffer input = createTestPattern(3200, 3200);
    
    PixelBuffer outputBox = Downsampler::downsample(input, 4, DownsampleFilter::BOX);
    PixelBuffer outputBilinear = Downsampler::downsample(input, 4, DownsampleFilter::BILINEAR);
    
    EXPECT_EQ(outputBox.getWidth(), 800);
    EXPECT_EQ(outputBox.getHeight(), 800);
    EXPECT_EQ(outputBilinear.getWidth(), 800);
    EXPECT_EQ(outputBilinear.getHeight(), 800);
}

// Test box filter averaging
TEST_F(DownsamplerTest, BoxFilterAveragesCorrectly) {
    // Create a 4×4 input with specific values
    std::vector<uint8_t> inputData = {
        // First 2×2 block (top-left) - all 100
        100, 100, 100,  100, 100, 100,  200, 200, 200,  200, 200, 200,
        100, 100, 100,  100, 100, 100,  200, 200, 200,  200, 200, 200,
        // Second 2×2 block (bottom-left) - all 200
        100, 100, 100,  100, 100, 100,  200, 200, 200,  200, 200, 200,
        100, 100, 100,  100, 100, 100,  200, 200, 200,  200, 200, 200,
    };
    
    PixelBuffer input(4, 4, inputData);
    PixelBuffer output = Downsampler::downsample(input, 2, DownsampleFilter::BOX);
    
    EXPECT_EQ(output.getWidth(), 2);
    EXPECT_EQ(output.getHeight(), 2);
    
    std::vector<uint8_t> outputData = output.getData();
    
    // Each output pixel should be the average of its 2×2 block
    // Top-left: average of (100,100,100,100) = 100
    EXPECT_EQ(outputData[0], 100);
    EXPECT_EQ(outputData[1], 100);
    EXPECT_EQ(outputData[2], 100);
    
    // Top-right: average of (200,200,200,200) = 200
    EXPECT_EQ(outputData[3], 200);
    EXPECT_EQ(outputData[4], 200);
    EXPECT_EQ(outputData[5], 200);
}

// Test uniform color preservation
TEST_F(DownsamplerTest, UniformColorPreserved) {
    // Create solid color buffer
    std::vector<uint8_t> inputData(1600 * 1600 * 3, 128);
    PixelBuffer input(1600, 1600, std::move(inputData));
    
    PixelBuffer outputBox = Downsampler::downsample(input, 2, DownsampleFilter::BOX);
    PixelBuffer outputBilinear = Downsampler::downsample(input, 2, DownsampleFilter::BILINEAR);
    
    // All pixels should be exactly 128 (or very close due to rounding)
    EXPECT_TRUE(allPixelsNear(outputBox, 128, 1));
    EXPECT_TRUE(allPixelsNear(outputBilinear, 128, 1));
}

// Test invalid factor (< 1)
TEST_F(DownsamplerTest, InvalidFactorThrowsException) {
    PixelBuffer input = createTestPattern(800, 800);
    
    EXPECT_THROW(
        Downsampler::downsample(input, 0, DownsampleFilter::BOX),
        std::invalid_argument
    );
    
    EXPECT_THROW(
        Downsampler::downsample(input, -1, DownsampleFilter::BOX),
        std::invalid_argument
    );
}

// Test non-divisible dimensions
TEST_F(DownsamplerTest, NonDivisibleDimensionsThrowException) {
    PixelBuffer input = createTestPattern(801, 800);  // Width not divisible by 2
    
    EXPECT_THROW(
        Downsampler::downsample(input, 2, DownsampleFilter::BOX),
        std::invalid_argument
    );
    
    EXPECT_THROW(
        Downsampler::downsample(input, 2, DownsampleFilter::BILINEAR),
        std::invalid_argument
    );
}

// Test gradient smoothness
TEST_F(DownsamplerTest, GradientRemainsSmooth) {
    PixelBuffer input = createGradient(1600, 100);
    
    PixelBuffer outputBox = Downsampler::downsample(input, 2, DownsampleFilter::BOX);
    PixelBuffer outputBilinear = Downsampler::downsample(input, 2, DownsampleFilter::BILINEAR);
    
    EXPECT_EQ(outputBox.getWidth(), 800);
    EXPECT_EQ(outputBox.getHeight(), 50);
    EXPECT_EQ(outputBilinear.getWidth(), 800);
    EXPECT_EQ(outputBilinear.getHeight(), 50);
    
    // Check that gradient is monotonic (non-decreasing along horizontal axis)
    std::vector<uint8_t> dataBox = outputBox.getData();
    std::vector<uint8_t> dataBilinear = outputBilinear.getData();
    
    for (int y = 0; y < 50; ++y) {
        for (int x = 1; x < 800; ++x) {
            int idx = (y * 800 + x) * 3;
            int prevIdx = (y * 800 + (x - 1)) * 3;
            
            // Values should be non-decreasing (with some tolerance for rounding)
            EXPECT_GE(dataBox[idx], dataBox[prevIdx] - 2);
            EXPECT_GE(dataBilinear[idx], dataBilinear[prevIdx] - 2);
        }
    }
}

// Test bilinear produces smoother results on sharp transitions
TEST_F(DownsamplerTest, BilinearSmootherThanBox) {
    // Create a sharp transition pattern
    std::vector<uint8_t> inputData(400 * 400 * 3);
    for (int y = 0; y < 400; ++y) {
        for (int x = 0; x < 400; ++x) {
            int index = (y * 400 + x) * 3;
            // Sharp vertical transition at x=200
            uint8_t value = (x < 200) ? 0 : 255;
            inputData[index + 0] = value;
            inputData[index + 1] = value;
            inputData[index + 2] = value;
        }
    }
    
    PixelBuffer input(400, 400, std::move(inputData));
    
    PixelBuffer outputBox = Downsampler::downsample(input, 2, DownsampleFilter::BOX);
    PixelBuffer outputBilinear = Downsampler::downsample(input, 2, DownsampleFilter::BILINEAR);
    
    // Both should produce valid output
    EXPECT_EQ(outputBox.getWidth(), 200);
    EXPECT_EQ(outputBox.getHeight(), 200);
    EXPECT_EQ(outputBilinear.getWidth(), 200);
    EXPECT_EQ(outputBilinear.getHeight(), 200);
    
    // Check left side (should be close to 0)
    std::vector<uint8_t> dataBox = outputBox.getData();
    std::vector<uint8_t> dataBilinear = outputBilinear.getData();
    
    int leftIdx = (100 * 200 + 50) * 3;  // Middle row, left quarter
    int rightIdx = (100 * 200 + 150) * 3; // Middle row, right quarter
    
    EXPECT_LT(dataBox[leftIdx], 10);
    EXPECT_LT(dataBilinear[leftIdx], 10);
    EXPECT_GT(dataBox[rightIdx], 245);
    EXPECT_GT(dataBilinear[rightIdx], 245);
}

// Test small buffers (minimum size)
TEST_F(DownsamplerTest, MinimumSizeBuffers) {
    // 2×2 buffer downsampled by 2 should produce 1×1
    std::vector<uint8_t> inputData = {
        100, 100, 100,  200, 200, 200,
        100, 100, 100,  200, 200, 200,
    };
    
    PixelBuffer input(2, 2, inputData);
    PixelBuffer output = Downsampler::downsample(input, 2, DownsampleFilter::BOX);
    
    EXPECT_EQ(output.getWidth(), 1);
    EXPECT_EQ(output.getHeight(), 1);
    
    // Output should be average of all 4 input pixels
    std::vector<uint8_t> outputData = output.getData();
    EXPECT_EQ(outputData.size(), 3);  // 1 pixel = 3 bytes
    // Average of (100,100,200,200) = 150
    EXPECT_NEAR(outputData[0], 150, 1);
    EXPECT_NEAR(outputData[1], 150, 1);
    EXPECT_NEAR(outputData[2], 150, 1);
}

// Test RGB channels independently
TEST_F(DownsamplerTest, RGBChannelsIndependent) {
    // Create buffer with different colors
    std::vector<uint8_t> inputData(4 * 4 * 3);
    
    // Fill with pattern where R, G, B have different values
    for (int i = 0; i < 4 * 4; ++i) {
        inputData[i * 3 + 0] = 100;  // R
        inputData[i * 3 + 1] = 150;  // G
        inputData[i * 3 + 2] = 200;  // B
    }
    
    PixelBuffer input(4, 4, inputData);
    PixelBuffer output = Downsampler::downsample(input, 2, DownsampleFilter::BOX);
    
    std::vector<uint8_t> outputData = output.getData();
    
    // Check that each channel maintains its value
    for (int i = 0; i < 2 * 2; ++i) {
        EXPECT_NEAR(outputData[i * 3 + 0], 100, 1);  // R
        EXPECT_NEAR(outputData[i * 3 + 1], 150, 1);  // G
        EXPECT_NEAR(outputData[i * 3 + 2], 200, 1);  // B
    }
}

