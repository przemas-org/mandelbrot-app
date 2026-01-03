#ifndef MANDELBROT_DATA_PROVIDER_H
#define MANDELBROT_DATA_PROVIDER_H

#include "data_provider.h"

class MandelbrotDataProvider : public IDataProvider {
public:

    ~MandelbrotDataProvider() override = default;

    std::unique_ptr<PixelBuffer> generateData(
        double xMin, double xMax, double yMin, double yMax, int width, int height) override;

};

#endif // MANDELBROT_DATA_PROVIDER_H