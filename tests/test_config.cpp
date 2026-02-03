#include <gtest/gtest.h>
#include "config.h"
#include <limits>
#include <cmath>

// Test fixture for AppConfig tests
class AppConfigTest : public ::testing::Test {
protected:
    AppConfig config;
    std::string errorMessage;

    void SetUp() override {
        config = AppConfig::createDefault();
        errorMessage.clear();
    }
};

// Test that default configuration is valid
TEST_F(AppConfigTest, DefaultConfigIsValid) {
    EXPECT_TRUE(config.validate(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

// Test that createDefault returns expected default values
TEST_F(AppConfigTest, CreateDefaultReturnsExpectedValues) {
    EXPECT_EQ(config.viewportWidth, 800);
    EXPECT_EQ(config.viewportHeight, 800);
    EXPECT_DOUBLE_EQ(config.initialXMin, -2.0);
    EXPECT_DOUBLE_EQ(config.initialXMax, 1.0);
    EXPECT_DOUBLE_EQ(config.initialYMin, -1.5);
    EXPECT_DOUBLE_EQ(config.initialYMax, 1.5);
    EXPECT_DOUBLE_EQ(config.zoomStepFactor, 1.2);
    EXPECT_DOUBLE_EQ(config.minZoomLevel, 0.1);
    EXPECT_DOUBLE_EQ(config.maxZoomLevel, 100000000000000000.0);
    EXPECT_EQ(config.refreshDelayMs, 700);
}

// Viewport dimension tests
TEST_F(AppConfigTest, InvalidViewportWidth_Zero) {
    config.viewportWidth = 0;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Viewport width must be positive"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidViewportWidth_Negative) {
    config.viewportWidth = -100;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Viewport width must be positive"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidViewportHeight_Zero) {
    config.viewportHeight = 0;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Viewport height must be positive"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidViewportHeight_Negative) {
    config.viewportHeight = -100;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Viewport height must be positive"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidViewportWidth_ExceedsMaximum) {
    config.viewportWidth = 10000;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Viewport width exceeds maximum"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidViewportHeight_ExceedsMaximum) {
    config.viewportHeight = 10000;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Viewport height exceeds maximum"), std::string::npos);
}

TEST_F(AppConfigTest, ValidViewportDimensions_EdgeCase) {
    config.viewportWidth = 1;
    config.viewportHeight = 1;
    EXPECT_TRUE(config.validate(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

TEST_F(AppConfigTest, ValidViewportDimensions_MaximumAllowed) {
    config.viewportWidth = 8192;
    config.viewportHeight = 8192;
    EXPECT_TRUE(config.validate(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

// Coordinate system bounds tests
TEST_F(AppConfigTest, InvalidCoordinateBounds_XMinEqualsXMax) {
    config.initialXMin = 1.0;
    config.initialXMax = 1.0;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("X_min"), std::string::npos);
    EXPECT_NE(errorMessage.find("must be less than X_max"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidCoordinateBounds_XMinGreaterThanXMax) {
    config.initialXMin = 2.0;
    config.initialXMax = 1.0;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("X_min"), std::string::npos);
    EXPECT_NE(errorMessage.find("must be less than X_max"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidCoordinateBounds_YMinEqualsYMax) {
    config.initialYMin = 1.0;
    config.initialYMax = 1.0;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Y_min"), std::string::npos);
    EXPECT_NE(errorMessage.find("must be less than Y_max"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidCoordinateBounds_YMinGreaterThanYMax) {
    config.initialYMin = 2.0;
    config.initialYMax = 1.0;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Y_min"), std::string::npos);
    EXPECT_NE(errorMessage.find("must be less than Y_max"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidCoordinateBounds_XMinInfinite) {
    config.initialXMin = std::numeric_limits<double>::infinity();
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Coordinate X bounds must be finite"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidCoordinateBounds_XMaxInfinite) {
    config.initialXMax = std::numeric_limits<double>::infinity();
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Coordinate X bounds must be finite"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidCoordinateBounds_YMinNaN) {
    config.initialYMin = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Coordinate Y bounds must be finite"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidCoordinateBounds_YMaxNaN) {
    config.initialYMax = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Coordinate Y bounds must be finite"), std::string::npos);
}

TEST_F(AppConfigTest, ValidCoordinateBounds_LargeRange) {
    config.initialXMin = -1000.0;
    config.initialXMax = 1000.0;
    config.initialYMin = -1000.0;
    config.initialYMax = 1000.0;
    EXPECT_TRUE(config.validate(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

TEST_F(AppConfigTest, ValidCoordinateBounds_SmallRange) {
    config.initialXMin = -0.001;
    config.initialXMax = 0.001;
    config.initialYMin = -0.001;
    config.initialYMax = 0.001;
    EXPECT_TRUE(config.validate(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

// Zoom level tests
TEST_F(AppConfigTest, InvalidZoomLevels_MinZoomZero) {
    config.minZoomLevel = 0.0;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Minimum zoom level must be positive"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidZoomLevels_MinZoomNegative) {
    config.minZoomLevel = -1.0;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Minimum zoom level must be positive"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidZoomLevels_MaxLessThanMin) {
    config.minZoomLevel = 10.0;
    config.maxZoomLevel = 5.0;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Maximum zoom level"), std::string::npos);
    EXPECT_NE(errorMessage.find("must be greater than minimum zoom level"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidZoomLevels_MaxEqualsMin) {
    config.minZoomLevel = 5.0;
    config.maxZoomLevel = 5.0;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Maximum zoom level"), std::string::npos);
    EXPECT_NE(errorMessage.find("must be greater than minimum zoom level"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidZoomLevels_MinZoomInfinite) {
    config.minZoomLevel = std::numeric_limits<double>::infinity();
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Minimum zoom level must be a finite value"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidZoomLevels_MaxZoomInfinite) {
    config.maxZoomLevel = std::numeric_limits<double>::infinity();
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Maximum zoom level must be a finite value"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidZoomLevels_MinZoomNaN) {
    config.minZoomLevel = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Minimum zoom level must be a finite value"), std::string::npos);
}

TEST_F(AppConfigTest, ValidZoomLevels_EdgeCase) {
    config.minZoomLevel = 0.001;
    config.maxZoomLevel = 0.002;
    EXPECT_TRUE(config.validate(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

// Zoom step factor tests
TEST_F(AppConfigTest, InvalidZoomStepFactor_One) {
    config.zoomStepFactor = 1.0;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Zoom step factor must be greater than 1.0"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidZoomStepFactor_LessThanOne) {
    config.zoomStepFactor = 0.5;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Zoom step factor must be greater than 1.0"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidZoomStepFactor_Negative) {
    config.zoomStepFactor = -2.0;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Zoom step factor must be greater than 1.0"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidZoomStepFactor_Infinite) {
    config.zoomStepFactor = std::numeric_limits<double>::infinity();
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Zoom step factor must be a finite value"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidZoomStepFactor_NaN) {
    config.zoomStepFactor = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Zoom step factor must be a finite value"), std::string::npos);
}

TEST_F(AppConfigTest, ValidZoomStepFactor_JustAboveOne) {
    config.zoomStepFactor = 1.001;
    EXPECT_TRUE(config.validate(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

TEST_F(AppConfigTest, ValidZoomStepFactor_Large) {
    config.zoomStepFactor = 100.0;
    EXPECT_TRUE(config.validate(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

// Refresh delay tests
TEST_F(AppConfigTest, InvalidRefreshDelay_Zero) {
    config.refreshDelayMs = 0;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Refresh delay must be positive"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidRefreshDelay_Negative) {
    config.refreshDelayMs = -100;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Refresh delay must be positive"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidRefreshDelay_ExceedsMaximum) {
    config.refreshDelayMs = 70000;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Refresh delay exceeds maximum"), std::string::npos);
}

TEST_F(AppConfigTest, ValidRefreshDelay_Minimum) {
    config.refreshDelayMs = 1;
    EXPECT_TRUE(config.validate(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

TEST_F(AppConfigTest, ValidRefreshDelay_Maximum) {
    config.refreshDelayMs = 60000;
    EXPECT_TRUE(config.validate(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

// Supersampling factor tests
TEST_F(AppConfigTest, InvalidSupersamplingFactor_Zero) {
    config.supersamplingFactor = 0;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Supersampling factor must be at least 1"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidSupersamplingFactor_Negative) {
    config.supersamplingFactor = -1;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Supersampling factor must be at least 1"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidSupersamplingFactor_Three) {
    config.supersamplingFactor = 3;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Supersampling factor must be 1 (disabled), 2 (2x), or 4 (4x)"), std::string::npos);
}

TEST_F(AppConfigTest, InvalidSupersamplingFactor_Eight) {
    config.supersamplingFactor = 8;
    EXPECT_FALSE(config.validate(errorMessage));
    EXPECT_NE(errorMessage.find("Supersampling factor must be 1 (disabled), 2 (2x), or 4 (4x)"), std::string::npos);
}

TEST_F(AppConfigTest, ValidSupersamplingFactor_One) {
    config.supersamplingFactor = 1;
    EXPECT_TRUE(config.validate(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

TEST_F(AppConfigTest, ValidSupersamplingFactor_Two) {
    config.supersamplingFactor = 2;
    EXPECT_TRUE(config.validate(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

TEST_F(AppConfigTest, ValidSupersamplingFactor_Four) {
    config.supersamplingFactor = 4;
    EXPECT_TRUE(config.validate(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

// Supersampling filter tests (enum is always valid)
TEST_F(AppConfigTest, ValidSupersamplingFilter_Box) {
    config.supersamplingFilter = DownsampleFilter::BOX;
    EXPECT_TRUE(config.validate(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

TEST_F(AppConfigTest, ValidSupersamplingFilter_Bilinear) {
    config.supersamplingFilter = DownsampleFilter::BILINEAR;
    EXPECT_TRUE(config.validate(errorMessage));
    EXPECT_TRUE(errorMessage.empty());
}

// Multiple errors test
TEST_F(AppConfigTest, MultipleValidationErrors) {
    config.viewportWidth = -1;
    config.viewportHeight = 0;
    config.initialXMin = 5.0;
    config.initialXMax = 1.0;
    config.minZoomLevel = -1.0;
    config.refreshDelayMs = 0;
    
    EXPECT_FALSE(config.validate(errorMessage));
    
    // Check that multiple errors are reported
    EXPECT_NE(errorMessage.find("Viewport width"), std::string::npos);
    EXPECT_NE(errorMessage.find("Viewport height"), std::string::npos);
    EXPECT_NE(errorMessage.find("X_min"), std::string::npos);
    EXPECT_NE(errorMessage.find("Minimum zoom level"), std::string::npos);
    EXPECT_NE(errorMessage.find("Refresh delay"), std::string::npos);
}

// Test printErrorToStderr (basic functionality test)
TEST(AppConfigStaticTest, PrintErrorToStderr) {
    // This test just ensures the function doesn't crash
    // In a real scenario, you might want to redirect stderr and check output
    EXPECT_NO_THROW(AppConfig::printErrorToStderr("Test error message"));
}

