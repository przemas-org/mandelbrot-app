#ifndef MANDELBROT_DATA_PROVIDER_H
#define MANDELBROT_DATA_PROVIDER_H

#include "data_provider.h"

class MandelbrotDataProvider : public IDataProvider {
public:

    ~MandelbrotDataProvider() override = default;

    std::unique_ptr<PixelBuffer> generateData(
        long double xMin, long double xMax, long double yMin, long double yMax, int width, int height) override;

};

#endif // MANDELBROT_DATA_PROVIDER_H