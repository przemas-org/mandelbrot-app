#include "downsampler.h"
#include <stdexcept>
#include <vector>
#include <cmath>

PixelBuffer Downsampler::downsample(
    const PixelBuffer& input, 
    int factor,
    DownsampleFilter filter)
{
    // Validate factor
    if (factor < 1) {
        throw std::invalid_argument("Downsampling factor must be at least 1");
    }
    
    // If factor is 1, return a copy (no downsampling needed)
    if (factor == 1) {
        return input;
    }
    
    // Get input dimensions
    int inputWidth = input.getWidth();
    int inputHeight = input.getHeight();
    
    // Validate that dimensions are divisible by factor
    if (inputWidth % factor != 0) {
        throw std::invalid_argument(
            "Input width (" + std::to_string(inputWidth) + 
            ") must be divisible by factor (" + std::to_string(factor) + ")"
        );
    }
    
    if (inputHeight % factor != 0) {
        throw std::invalid_argument(
            "Input height (" + std::to_string(inputHeight) + 
            ") must be divisible by factor (" + std::to_string(factor) + ")"
        );
    }
    
    // Dispatch to appropriate filter algorithm
    switch (filter) {
        case DownsampleFilter::BOX:
            return downsampleBox(input, factor);
        case DownsampleFilter::BILINEAR:
            return downsampleBilinear(input, factor);
        default:
            throw std::invalid_argument("Unknown downsampling filter");
    }
}

PixelBuffer Downsampler::downsampleBox(const PixelBuffer& input, int factor) {
    int inputWidth = input.getWidth();
    int inputHeight = input.getHeight();
    int outputWidth = inputWidth / factor;
    int outputHeight = inputHeight / factor;
    
    // Get input data
    std::vector<uint8_t> inputData = input.getData();
    
    // Allocate output buffer
    std::vector<uint8_t> outputData(outputWidth * outputHeight * 3);
    
    // Number of pixels to average per output pixel
    int blockSize = factor * factor;
    
    // Process each output pixel
    for (int outY = 0; outY < outputHeight; ++outY) {
        for (int outX = 0; outX < outputWidth; ++outX) {
            // Accumulate RGB values from corresponding input block
            double sumR = 0.0;
            double sumG = 0.0;
            double sumB = 0.0;
            
            // Iterate over the factor×factor block in input image
            int inYStart = outY * factor;
            int inXStart = outX * factor;
            
            for (int dy = 0; dy < factor; ++dy) {
                for (int dx = 0; dx < factor; ++dx) {
                    int inX = inXStart + dx;
                    int inY = inYStart + dy;
                    
                    // Calculate input pixel index
                    int inIndex = (inY * inputWidth + inX) * 3;
                    
                    sumR += inputData[inIndex + 0];
                    sumG += inputData[inIndex + 1];
                    sumB += inputData[inIndex + 2];
                }
            }
            
            // Calculate average and store in output
            int outIndex = (outY * outputWidth + outX) * 3;
            outputData[outIndex + 0] = clampToByte(sumR / blockSize);
            outputData[outIndex + 1] = clampToByte(sumG / blockSize);
            outputData[outIndex + 2] = clampToByte(sumB / blockSize);
        }
    }
    
    return PixelBuffer(outputWidth, outputHeight, std::move(outputData));
}

PixelBuffer Downsampler::downsampleBilinear(const PixelBuffer& input, int factor) {
    int inputWidth = input.getWidth();
    int inputHeight = input.getHeight();
    int outputWidth = inputWidth / factor;
    int outputHeight = inputHeight / factor;
    
    // Get input data
    std::vector<uint8_t> inputData = input.getData();
    
    // Allocate output buffer
    std::vector<uint8_t> outputData(outputWidth * outputHeight * 3);
    
    // For bilinear interpolation, we'll use a weighted average approach
    // Each output pixel corresponds to a region in the input image
    // We'll sample at the center of each output pixel's corresponding region
    
    double invFactor = 1.0 / factor;
    
    for (int outY = 0; outY < outputHeight; ++outY) {
        for (int outX = 0; outX < outputWidth; ++outX) {
            // Calculate the center position in input image coordinates
            // that this output pixel represents
            double inXCenter = (outX + 0.5) * factor - 0.5;
            double inYCenter = (outY + 0.5) * factor - 0.5;
            
            // For better quality, average the entire block with bilinear weights
            // Use tent filter (triangle filter) centered on the output pixel
            double sumR = 0.0;
            double sumG = 0.0;
            double sumB = 0.0;
            double weightSum = 0.0;
            
            // Iterate over the factor×factor block
            int inYStart = outY * factor;
            int inXStart = outX * factor;
            
            for (int dy = 0; dy < factor; ++dy) {
                for (int dx = 0; dx < factor; ++dx) {
                    int inX = inXStart + dx;
                    int inY = inYStart + dy;
                    
                    // Calculate distance from center (for weighting)
                    double distX = std::abs(inX - inXCenter);
                    double distY = std::abs(inY - inYCenter);
                    
                    // Tent filter weight (linear falloff from center)
                    double weightX = std::max(0.0, 1.0 - distX * invFactor);
                    double weightY = std::max(0.0, 1.0 - distY * invFactor);
                    double weight = weightX * weightY;
                    
                    // Get pixel value
                    int inIndex = (inY * inputWidth + inX) * 3;
                    
                    sumR += inputData[inIndex + 0] * weight;
                    sumG += inputData[inIndex + 1] * weight;
                    sumB += inputData[inIndex + 2] * weight;
                    weightSum += weight;
                }
            }
            
            // Normalize by total weight and store
            int outIndex = (outY * outputWidth + outX) * 3;
            if (weightSum > 0.0) {
                outputData[outIndex + 0] = clampToByte(sumR / weightSum);
                outputData[outIndex + 1] = clampToByte(sumG / weightSum);
                outputData[outIndex + 2] = clampToByte(sumB / weightSum);
            } else {
                // Fallback (should never happen)
                outputData[outIndex + 0] = 0;
                outputData[outIndex + 1] = 0;
                outputData[outIndex + 2] = 0;
            }
        }
    }
    
    return PixelBuffer(outputWidth, outputHeight, std::move(outputData));
}

