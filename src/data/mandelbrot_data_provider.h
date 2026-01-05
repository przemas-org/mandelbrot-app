#ifndef MANDELBROT_DATA_PROVIDER_H
#define MANDELBROT_DATA_PROVIDER_H

#include "data_provider.h"
#include "mandelbrot_set.h"

class MandelbrotDataProvider : public IDataProvider {
public:

    MandelbrotDataProvider(int width, int height);
    ~MandelbrotDataProvider() override = default;

    std::unique_ptr<PixelBuffer> generateData(
        long double xMin, long double xMax, long double yMin, long double yMax, int width, int height) override;

private:
    mandelbrot::MandelbrotRenderer mandelbrotRenderer_;
};

#endif // MANDELBROT_DATA_PROVIDER_H