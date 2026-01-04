#include <gtest/gtest.h>
#include "../src/rendering/coordinate_mapper.h"
#include <cmath>

// Test fixture for CoordinateMapper tests
class CoordinateMapperTest : public ::testing::Test {
protected:
    // Default test configuration matching DAR-7 requirements
    static constexpr long double INITIAL_X_MIN = -2.0;
    static constexpr long double INITIAL_X_MAX = 1.0;
    static constexpr long double INITIAL_Y_MIN = -1.5;
    static constexpr long double INITIAL_Y_MAX = 1.5;
    static constexpr int VIEWPORT_WIDTH = 800;
    static constexpr int VIEWPORT_HEIGHT = 800;
    
    // Tolerance for floating-point comparisons
    static constexpr long double EPSILON = 1e-10;
    static constexpr long double SCREEN_EPSILON = 1.0;  // 1 pixel tolerance for round-trip
    
    void SetUp() override {
        mapper = new CoordinateMapper(INITIAL_X_MIN, INITIAL_X_MAX,
                                      INITIAL_Y_MIN, INITIAL_Y_MAX,
                                      VIEWPORT_WIDTH, VIEWPORT_HEIGHT);
    }
    
    void TearDown() override {
        delete mapper;
    }
    
    CoordinateMapper* mapper;
};

// Test 1: Default mapping with no zoom or pan
TEST_F(CoordinateMapperTest, DefaultMapping) {
    long double xMin, xMax, yMin, yMax;
    mapper->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    EXPECT_DOUBLE_EQ(xMin, INITIAL_X_MIN);
    EXPECT_DOUBLE_EQ(xMax, INITIAL_X_MAX);
    EXPECT_DOUBLE_EQ(yMin, INITIAL_Y_MIN);
    EXPECT_DOUBLE_EQ(yMax, INITIAL_Y_MAX);
    EXPECT_DOUBLE_EQ(mapper->getZoomLevel(), 1.0);
}

// Test 2: Corner mapping - Top-left corner
TEST_F(CoordinateMapperTest, CornerMapping_TopLeft) {
    auto [worldX, worldY] = mapper->screenToWorld(0, 0);
    
    EXPECT_NEAR(worldX, INITIAL_X_MIN, EPSILON);
    EXPECT_NEAR(worldY, INITIAL_Y_MAX, EPSILON);  // Screen Y=0 is top = world Y max
}

// Test 3: Corner mapping - Top-right corner
TEST_F(CoordinateMapperTest, CornerMapping_TopRight) {
    auto [worldX, worldY] = mapper->screenToWorld(VIEWPORT_WIDTH, 0);
    
    EXPECT_NEAR(worldX, INITIAL_X_MAX, EPSILON);
    EXPECT_NEAR(worldY, INITIAL_Y_MAX, EPSILON);
}

// Test 4: Corner mapping - Bottom-left corner
TEST_F(CoordinateMapperTest, CornerMapping_BottomLeft) {
    auto [worldX, worldY] = mapper->screenToWorld(0, VIEWPORT_HEIGHT);
    
    EXPECT_NEAR(worldX, INITIAL_X_MIN, EPSILON);
    EXPECT_NEAR(worldY, INITIAL_Y_MIN, EPSILON);  // Screen Y=max is bottom = world Y min
}

// Test 5: Corner mapping - Bottom-right corner
TEST_F(CoordinateMapperTest, CornerMapping_BottomRight) {
    auto [worldX, worldY] = mapper->screenToWorld(VIEWPORT_WIDTH, VIEWPORT_HEIGHT);
    
    EXPECT_NEAR(worldX, INITIAL_X_MAX, EPSILON);
    EXPECT_NEAR(worldY, INITIAL_Y_MIN, EPSILON);
}

// Test 6: Center point mapping
TEST_F(CoordinateMapperTest, CenterPointMapping) {
    auto [worldX, worldY] = mapper->screenToWorld(VIEWPORT_WIDTH / 2, VIEWPORT_HEIGHT / 2);
    
    long double expectedCenterX = (INITIAL_X_MIN + INITIAL_X_MAX) / 2.0;
    long double expectedCenterY = (INITIAL_Y_MIN + INITIAL_Y_MAX) / 2.0;
    
    EXPECT_NEAR(worldX, expectedCenterX, EPSILON);
    EXPECT_NEAR(worldY, expectedCenterY, EPSILON);
}

// Test 7: Round-trip accuracy - screen to world to screen
TEST_F(CoordinateMapperTest, RoundTripAccuracy_ScreenToWorldToScreen) {
    // Test several points across the viewport
    std::vector<std::pair<int, int>> testPoints = {
        {0, 0},
        {400, 400},
        {800, 800},
        {200, 600},
        {750, 150}
    };
    
    for (const auto& [origScreenX, origScreenY] : testPoints) {
        auto [worldX, worldY] = mapper->screenToWorld(origScreenX, origScreenY);
        auto [screenX, screenY] = mapper->worldToScreen(worldX, worldY);
        
        EXPECT_NEAR(screenX, origScreenX, SCREEN_EPSILON) 
            << "Failed for point (" << origScreenX << ", " << origScreenY << ")";
        EXPECT_NEAR(screenY, origScreenY, SCREEN_EPSILON)
            << "Failed for point (" << origScreenX << ", " << origScreenY << ")";
    }
}

// Test 8: Round-trip accuracy - world to screen to world
TEST_F(CoordinateMapperTest, RoundTripAccuracy_WorldToScreenToWorld) {
    // Test several points in world coordinates
    std::vector<std::pair<long double, long double>> testPoints = {
        {-2.0, 1.5},
        {-0.5, 0.0},
        {1.0, -1.5},
        {0.0, 0.5},
        {-1.0, -1.0}
    };
    
    // Tolerance for world-to-screen-to-world should account for pixel quantization
    // With 800x800 viewport and 3.0 world X range, each pixel = 3.0/800 = 0.00375
    long double worldRoundTripEpsilon = 0.005;  // Roughly 1-2 pixels of error is acceptable
    
    for (const auto& [origWorldX, origWorldY] : testPoints) {
        auto [screenX, screenY] = mapper->worldToScreen(origWorldX, origWorldY);
        auto [worldX, worldY] = mapper->screenToWorld(screenX, screenY);
        
        EXPECT_NEAR(worldX, origWorldX, worldRoundTripEpsilon)
            << "Failed for point (" << origWorldX << ", " << origWorldY << ")";
        EXPECT_NEAR(worldY, origWorldY, worldRoundTripEpsilon)
            << "Failed for point (" << origWorldX << ", " << origWorldY << ")";
    }
}

// Test 9: Zoom functionality - 2x zoom
TEST_F(CoordinateMapperTest, Zoom_2x) {
    mapper->setZoom(2.0);
    
    EXPECT_DOUBLE_EQ(mapper->getZoomLevel(), 2.0);
    
    long double xMin, xMax, yMin, yMax;
    mapper->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // At 2x zoom, visible range should be halved
    long double expectedRangeX = (INITIAL_X_MAX - INITIAL_X_MIN) / 2.0;
    long double expectedRangeY = (INITIAL_Y_MAX - INITIAL_Y_MIN) / 2.0;
    
    EXPECT_NEAR(xMax - xMin, expectedRangeX, EPSILON);
    EXPECT_NEAR(yMax - yMin, expectedRangeY, EPSILON);
    
    // Center should remain at initial center
    long double centerX = (xMin + xMax) / 2.0;
    long double centerY = (yMin + yMax) / 2.0;
    long double expectedCenterX = (INITIAL_X_MIN + INITIAL_X_MAX) / 2.0;
    long double expectedCenterY = (INITIAL_Y_MIN + INITIAL_Y_MAX) / 2.0;
    
    EXPECT_NEAR(centerX, expectedCenterX, EPSILON);
    EXPECT_NEAR(centerY, expectedCenterY, EPSILON);
}

// Test 10: Zoom precision at 10000x magnification
TEST_F(CoordinateMapperTest, ZoomPrecision_10000x) {
    mapper->setZoom(10000.0);
    
    EXPECT_DOUBLE_EQ(mapper->getZoomLevel(), 10000.0);
    
    long double xMin, xMax, yMin, yMax;
    mapper->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // At 10000x zoom, visible range is very small
    long double rangeX = xMax - xMin;
    long double rangeY = yMax - yMin;
    
    EXPECT_GT(rangeX, 0.0);
    EXPECT_GT(rangeY, 0.0);
    
    // Test that coordinate differences are still accurate
    auto [world1X, world1Y] = mapper->screenToWorld(400, 400);
    auto [world2X, world2Y] = mapper->screenToWorld(401, 401);
    
    long double diffX = std::abs(world2X - world1X);
    long double diffY = std::abs(world2Y - world1Y);
    
    // Differences should be very small but non-zero and accurate
    EXPECT_GT(diffX, EPSILON);
    EXPECT_GT(diffY, EPSILON);
    EXPECT_LT(diffX, rangeX);  // Should be less than total range
    EXPECT_LT(diffY, rangeY);
}

// Test 11: Pan functionality
TEST_F(CoordinateMapperTest, PanFunctionality) {
    mapper->setPan(0.5, 0.3);
    
    long double xMin, xMax, yMin, yMax;
    mapper->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Center should be shifted by pan offset (within constraints)
    long double centerX = (xMin + xMax) / 2.0;
    long double centerY = (yMin + yMax) / 2.0;
    
    long double initialCenterX = (INITIAL_X_MIN + INITIAL_X_MAX) / 2.0;
    long double initialCenterY = (INITIAL_Y_MIN + INITIAL_Y_MAX) / 2.0;
    
    EXPECT_NEAR(centerX, initialCenterX + 0.5, EPSILON);
    EXPECT_NEAR(centerY, initialCenterY + 0.3, EPSILON);
}

// Test 12: Pan constraints - center cannot leave initial bounds (X)
TEST_F(CoordinateMapperTest, PanConstraints_XBounds) {
    // Try to pan far to the right
    mapper->setPan(10.0, 0.0);
    
    long double xMin, xMax, yMin, yMax;
    mapper->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    long double centerX = (xMin + xMax) / 2.0;
    
    // Center should be clamped to initial max
    EXPECT_LE(centerX, INITIAL_X_MAX);
    EXPECT_GE(centerX, INITIAL_X_MIN);
}

// Test 13: Pan constraints - center cannot leave initial bounds (Y)
TEST_F(CoordinateMapperTest, PanConstraints_YBounds) {
    // Try to pan far down
    mapper->setPan(0.0, -10.0);
    
    long double xMin, xMax, yMin, yMax;
    mapper->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    long double centerY = (yMin + yMax) / 2.0;
    
    // Center should be clamped to initial min
    EXPECT_LE(centerY, INITIAL_Y_MAX);
    EXPECT_GE(centerY, INITIAL_Y_MIN);
}

// Test 14: Combined zoom and pan
TEST_F(CoordinateMapperTest, ZoomAndPan_Combined) {
    mapper->setZoom(4.0);
    mapper->setPan(0.2, -0.3);
    
    // Verify zoom level
    EXPECT_DOUBLE_EQ(mapper->getZoomLevel(), 4.0);
    
    // Verify center has moved with pan
    long double xMin, xMax, yMin, yMax;
    mapper->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    long double centerX = (xMin + xMax) / 2.0;
    long double centerY = (yMin + yMax) / 2.0;
    
    long double initialCenterX = (INITIAL_X_MIN + INITIAL_X_MAX) / 2.0;
    long double initialCenterY = (INITIAL_Y_MIN + INITIAL_Y_MAX) / 2.0;
    
    EXPECT_NEAR(centerX, initialCenterX + 0.2, EPSILON);
    EXPECT_NEAR(centerY, initialCenterY - 0.3, EPSILON);
    
    // Verify range is reduced by zoom
    long double expectedRangeX = (INITIAL_X_MAX - INITIAL_X_MIN) / 4.0;
    long double expectedRangeY = (INITIAL_Y_MAX - INITIAL_Y_MIN) / 4.0;
    
    EXPECT_NEAR(xMax - xMin, expectedRangeX, EPSILON);
    EXPECT_NEAR(yMax - yMin, expectedRangeY, EPSILON);
}

// Test 15: Reset functionality
TEST_F(CoordinateMapperTest, ResetFunctionality) {
    // Apply zoom and pan
    mapper->setZoom(5.0);
    mapper->setPan(1.0, -1.0);
    
    // Reset to initial state
    mapper->reset();
    
    EXPECT_DOUBLE_EQ(mapper->getZoomLevel(), 1.0);
    
    long double xMin, xMax, yMin, yMax;
    mapper->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    EXPECT_DOUBLE_EQ(xMin, INITIAL_X_MIN);
    EXPECT_DOUBLE_EQ(xMax, INITIAL_X_MAX);
    EXPECT_DOUBLE_EQ(yMin, INITIAL_Y_MIN);
    EXPECT_DOUBLE_EQ(yMax, INITIAL_Y_MAX);
}

// Test 16: Validate bounds - valid cases
TEST_F(CoordinateMapperTest, ValidateBounds_ValidCases) {
    EXPECT_TRUE(mapper->validateBounds(-2.0, 1.0, -1.5, 1.5));
    EXPECT_TRUE(mapper->validateBounds(0.0, 1.0, 0.0, 1.0));
    EXPECT_TRUE(mapper->validateBounds(-10.0, 10.0, -10.0, 10.0));
}

// Test 17: Validate bounds - invalid cases
TEST_F(CoordinateMapperTest, ValidateBounds_InvalidCases) {
    // xMin > xMax
    EXPECT_FALSE(mapper->validateBounds(1.0, -2.0, -1.5, 1.5));
    
    // yMin > yMax
    EXPECT_FALSE(mapper->validateBounds(-2.0, 1.0, 1.5, -1.5));
    
    // Both inverted
    EXPECT_FALSE(mapper->validateBounds(1.0, -2.0, 1.5, -1.5));
    
    // Equal bounds (not strictly less than)
    EXPECT_FALSE(mapper->validateBounds(-2.0, -2.0, -1.5, 1.5));
    EXPECT_FALSE(mapper->validateBounds(-2.0, 1.0, 1.5, 1.5));
}

// Test 18: Viewport resize
TEST_F(CoordinateMapperTest, ViewportResize) {
    mapper->setViewportSize(1600, 1200);
    
    // Verify round-trip still works with new dimensions
    auto [worldX, worldY] = mapper->screenToWorld(800, 600);
    auto [screenX, screenY] = mapper->worldToScreen(worldX, worldY);
    
    EXPECT_NEAR(screenX, 800, SCREEN_EPSILON);
    EXPECT_NEAR(screenY, 600, SCREEN_EPSILON);
    
    // Center should still map correctly
    long double expectedCenterX = (INITIAL_X_MIN + INITIAL_X_MAX) / 2.0;
    long double expectedCenterY = (INITIAL_Y_MIN + INITIAL_Y_MAX) / 2.0;
    
    EXPECT_NEAR(worldX, expectedCenterX, EPSILON);
    EXPECT_NEAR(worldY, expectedCenterY, EPSILON);
}

// Test 19: Matrix generation - identity case
TEST_F(CoordinateMapperTest, MatrixGeneration_Identity) {
    float matrix[16];
    mapper->calculateViewMatrix(matrix);
    
    // Verify matrix is not all zeros
    bool hasNonZero = false;
    for (int i = 0; i < 16; ++i) {
        if (matrix[i] != 0.0f) {
            hasNonZero = true;
            break;
        }
    }
    EXPECT_TRUE(hasNonZero);
    
    // Verify specific matrix properties
    // For orthographic projection with bounds [-2, 1] × [-1.5, 1.5]:
    // m[0] = 2/(1-(-2)) = 2/3
    // m[5] = 2/(1.5-(-1.5)) = 2/3
    EXPECT_NEAR(matrix[0], 2.0f / 3.0f, 1e-6f);
    EXPECT_NEAR(matrix[5], 2.0f / 3.0f, 1e-6f);
    EXPECT_FLOAT_EQ(matrix[10], -1.0f);
    EXPECT_FLOAT_EQ(matrix[15], 1.0f);
}

// Test 20: Matrix generation - with zoom
TEST_F(CoordinateMapperTest, MatrixGeneration_WithZoom) {
    mapper->setZoom(2.0);
    
    float matrix[16];
    mapper->calculateViewMatrix(matrix);
    
    // At 2x zoom, the coordinate range is halved, so matrix scale should long double
    // m[0] should be approximately 2/(0.75) = 2.666... (half the X range)
    // m[5] should be approximately 2/(0.75) = 2.666... (half the Y range)
    long double expectedScale = 2.0 / ((INITIAL_X_MAX - INITIAL_X_MIN) / 2.0);
    
    EXPECT_NEAR(matrix[0], static_cast<float>(expectedScale), 1e-5f);
    EXPECT_NEAR(matrix[5], static_cast<float>(expectedScale), 1e-5f);
}

// Test 21: Negative coordinates handling
TEST_F(CoordinateMapperTest, NegativeCoordinates) {
    // Test with negative world coordinates
    auto [screenX, screenY] = mapper->worldToScreen(-1.5, -1.0);
    auto [worldX, worldY] = mapper->screenToWorld(screenX, screenY);
    
    // Use larger tolerance for world-to-screen-to-world round-trip due to pixel quantization
    long double worldRoundTripEpsilon = 0.005;
    EXPECT_NEAR(worldX, -1.5, worldRoundTripEpsilon);
    EXPECT_NEAR(worldY, -1.0, worldRoundTripEpsilon);
}

// Test 22: Extreme zoom levels - minimum
TEST_F(CoordinateMapperTest, ExtremeZoom_Minimum) {
    mapper->setZoom(0.05);  // Try to set below minimum (0.1)
    
    // Should be clamped to minimum
    EXPECT_GE(mapper->getZoomLevel(), 0.1);
}

// Test 23: Extreme zoom levels - maximum
TEST_F(CoordinateMapperTest, ExtremeZoom_Maximum) {
    mapper->setZoom(20000.0);  // Try to set above maximum (10000.0)
    
    // Should be clamped to maximum
    EXPECT_LE(mapper->getZoomLevel(), 10000.0);
}

// Test 24: Coordinates outside visible bounds
TEST_F(CoordinateMapperTest, CoordinatesOutsideBounds) {
    // World coordinates outside initial bounds should still map to screen coordinates
    auto [screenX, screenY] = mapper->worldToScreen(5.0, 5.0);
    
    // Should extrapolate (screen coords will be outside viewport)
    EXPECT_GT(screenX, VIEWPORT_WIDTH);
    EXPECT_LT(screenY, 0);  // Y is flipped, so high world Y maps to negative screen Y
}

// Test 25: High precision at extreme zoom
TEST_F(CoordinateMapperTest, HighPrecisionAtExtremeZoom) {
    mapper->setZoom(10000.0);
    
    // Test two very close points
    auto [world1X, world1Y] = mapper->screenToWorld(400, 400);
    auto [world2X, world2Y] = mapper->screenToWorld(400, 401);
    
    // Difference should be tiny but still measurable
    long double diffY = std::abs(world2Y - world1Y);
    
    EXPECT_GT(diffY, 1e-10);  // Should exceed our precision requirement
    EXPECT_LT(diffY, 1e-4);   // Should be very small at 10000x zoom
}

