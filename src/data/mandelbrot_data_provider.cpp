#include "mandelbrot_data_provider.h"
#include "mandelbrot_set.h"

// Generate data implementation
std::unique_ptr<PixelBuffer> MandelbrotDataProvider::generateData(
    const long double xMin, const long double xMax,
    const long double yMin, const long double yMax,
    const int width, const int height
) {
    mandelbrot::MandelbrotConfig config {
        std::thread::hardware_concurrency(),
        static_cast<std::uint32_t>(width),
        static_cast<std::uint32_t>(height),
        16300,
    };

    mandelbrot::MandelbrotRenderer mandelbrotRenderer {config};

    const auto mandelbrotSet = mandelbrotRenderer.render(xMin, xMax, yMax, yMin);

    return std::make_unique<PixelBuffer>(mandelbrotSet.width, mandelbrotSet.height, std::move(mandelbrotSet.pixels));;
}