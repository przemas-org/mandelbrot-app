#include "mandelbrot_data_provider.h"

MandelbrotDataProvider::MandelbrotDataProvider(int width, int height)
    : mandelbrotRenderer_({
        std::thread::hardware_concurrency(),
        static_cast<std::uint32_t>(width),
        static_cast<std::uint32_t>(height),
        24000,
    }) {
}

// Generate data implementation
std::unique_ptr<PixelBuffer> MandelbrotDataProvider::generateData(
    const long double xMin, const long double xMax,
    const long double yMin, const long double yMax,
    const int, const int
) {
    const auto mandelbrotSet = mandelbrotRenderer_.render(xMin, xMax, yMax, yMin);

    return std::make_unique<PixelBuffer>(mandelbrotSet.width, mandelbrotSet.height, std::move(mandelbrotSet.pixels));;
}