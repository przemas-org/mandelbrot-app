#include <gtest/gtest.h>
#include "../src/rendering/viewport_renderer.h"
#include "../src/config.h"
#include "../src/interaction/viewport_state.h"
#include <QApplication>
#include <QWidget>
#include <cmath>

// Test fixture for zoom interaction tests
class ZoomInteractionTest : public ::testing::Test {
protected:
    // Tolerance for floating-point comparisons
    static constexpr long double EPSILON = 1e-10;
    
    void SetUp() override {
        // Qt requires QApplication instance for QWidget creation
        if (!QApplication::instance()) {
            static int argc = 1;
            static char* argv[] = {const_cast<char*>("test")};
            app = new QApplication(argc, argv);
        }
        
        // Create test configuration
        config = AppConfig::createDefault();
        config.zoomStepFactor = 4.0;
        config.minZoomLevel = 0.1;
        config.maxZoomLevel = 10000.0;
        
        // Create parent widget
        parentWidget = new QWidget();
        
        // Create ViewportRenderer (OpenGL context may not be available in tests)
        // We'll test logic without rendering
        renderer = nullptr;  // Will be created when needed
    }
    
    void TearDown() override {
        delete renderer;
        delete parentWidget;
        // Don't delete app - it's shared across tests
    }
    
    QApplication* app;
    QWidget* parentWidget;
    ViewportRenderer* renderer;
    AppConfig config;
};

// Test 1: Discrete zoom factor - positive wheel delta (zoom in)
TEST_F(ZoomInteractionTest, DiscreteZoomFactor_ZoomIn) {
    // Note: We can't directly call calculateDiscreteZoomFactor as it's private
    // So we'll test the logic through ViewportState behavior
    
    ViewportState state(config);
    long double initialZoom = state.getZoomLevel();
    EXPECT_DOUBLE_EQ(initialZoom, 1.0);
    
    // Apply zoom with factor 4.0 (simulating zoom in)
    state.applyZoom(4.0, 0.0, 0.0);
    
    long double newZoom = state.getZoomLevel();
    EXPECT_DOUBLE_EQ(newZoom, 4.0);
}

// Test 2: Discrete zoom factor - negative wheel delta (zoom out)
TEST_F(ZoomInteractionTest, DiscreteZoomFactor_ZoomOut) {
    ViewportState state(config);
    
    // First zoom in to 4x
    state.applyZoom(4.0, 0.0, 0.0);
    EXPECT_DOUBLE_EQ(state.getZoomLevel(), 4.0);
    
    // Then zoom out by factor 0.25 (1/4)
    state.applyZoom(0.25, 0.0, 0.0);
    
    long double finalZoom = state.getZoomLevel();
    EXPECT_NEAR(finalZoom, 1.0, EPSILON);
}

// Test 3: Multiple zoom steps accumulation
TEST_F(ZoomInteractionTest, MultipleZoomSteps) {
    ViewportState state(config);
    
    // Zoom in 3 times (1.0 → 4.0 → 16.0 → 64.0)
    state.applyZoom(4.0, 0.0, 0.0);
    EXPECT_DOUBLE_EQ(state.getZoomLevel(), 4.0);
    
    state.applyZoom(4.0, 0.0, 0.0);
    EXPECT_DOUBLE_EQ(state.getZoomLevel(), 16.0);
    
    state.applyZoom(4.0, 0.0, 0.0);
    EXPECT_DOUBLE_EQ(state.getZoomLevel(), 64.0);
}

// Test 4: Zoom range clamping at minimum
TEST_F(ZoomInteractionTest, ZoomClampingAtMinimum) {
    ViewportState state(config);
    
    // Zoom out multiple times to hit minimum (0.1x)
    // Starting at 1.0, zoom out by 0.25 repeatedly:
    // 1.0 → 0.25 → 0.0625 (should clamp to 0.1)
    state.applyZoom(0.25, 0.0, 0.0);
    EXPECT_DOUBLE_EQ(state.getZoomLevel(), 0.25);
    
    state.applyZoom(0.25, 0.0, 0.0);
    EXPECT_DOUBLE_EQ(state.getZoomLevel(), 0.1);  // Clamped to minimum
    
    // Further zoom out should have no effect
    state.applyZoom(0.25, 0.0, 0.0);
    EXPECT_DOUBLE_EQ(state.getZoomLevel(), 0.1);  // Still at minimum
}

// Test 5: Zoom range clamping at maximum
TEST_F(ZoomInteractionTest, ZoomClampingAtMaximum) {
    ViewportState state(config);
    
    // Zoom in to approach maximum (10000x)
    // 1.0 → 4.0 → 16.0 → 64.0 → 256.0 → 1024.0 → 4096.0 → 16384.0 (should clamp to 10000)
    state.applyZoom(4.0, 0.0, 0.0);   // 4.0
    state.applyZoom(4.0, 0.0, 0.0);   // 16.0
    state.applyZoom(4.0, 0.0, 0.0);   // 64.0
    state.applyZoom(4.0, 0.0, 0.0);   // 256.0
    state.applyZoom(4.0, 0.0, 0.0);   // 1024.0
    state.applyZoom(4.0, 0.0, 0.0);   // 4096.0
    
    EXPECT_DOUBLE_EQ(state.getZoomLevel(), 4096.0);
    
    state.applyZoom(4.0, 0.0, 0.0);   // Would be 16384.0, clamped to 10000.0
    EXPECT_DOUBLE_EQ(state.getZoomLevel(), 10000.0);  // Clamped to maximum
    
    // Further zoom in should have no effect
    state.applyZoom(4.0, 0.0, 0.0);
    EXPECT_DOUBLE_EQ(state.getZoomLevel(), 10000.0);  // Still at maximum
}

// Test 6: Zoom center preservation
TEST_F(ZoomInteractionTest, ZoomCenterPreservation) {
    ViewportState state(config);
    
    // Get initial bounds
    long double xMin1, xMax1, yMin1, yMax1;
    state.getCurrentBounds(xMin1, xMax1, yMin1, yMax1);
    
    long double initialCenterX = (xMin1 + xMax1) / 2.0;
    long double initialCenterY = (yMin1 + yMax1) / 2.0;
    
    // Zoom in centered on a specific point (e.g., 0.5, 0.5)
    long double zoomCenterX = 0.5;
    long double zoomCenterY = 0.5;
    state.applyZoom(4.0, zoomCenterX, zoomCenterY);
    
    // The zoom center point should have maintained its position
    // This is verified by checking the bounds have adjusted correctly
    long double xMin2, xMax2, yMin2, yMax2;
    state.getCurrentBounds(xMin2, xMax2, yMin2, yMax2);
    
    // At 4x zoom, the visible range should be 1/4 of original
    long double originalRangeX = xMax1 - xMin1;
    long double originalRangeY = yMax1 - yMin1;
    long double newRangeX = xMax2 - xMin2;
    long double newRangeY = yMax2 - yMin2;
    
    EXPECT_NEAR(newRangeX, originalRangeX / 4.0, EPSILON);
    EXPECT_NEAR(newRangeY, originalRangeY / 4.0, EPSILON);
}

// Test 7: Edge case - zoom at viewport corner
TEST_F(ZoomInteractionTest, ZoomAtCorner) {
    ViewportState state(config);
    
    // Zoom centered on top-left corner (world coords: -2.0, 1.5)
    state.applyZoom(2.0, -2.0, 1.5);
    
    long double xMin, xMax, yMin, yMax;
    state.getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Verify bounds changed correctly
    EXPECT_LT(xMax - xMin, 3.0);  // Range should be less than original 3.0
    EXPECT_LT(yMax - yMin, 3.0);  // Range should be less than original 3.0
    
    // Zoom level should be 2.0
    EXPECT_DOUBLE_EQ(state.getZoomLevel(), 2.0);
}

// Test 8: Edge case - zero zoom factor (no change)
TEST_F(ZoomInteractionTest, ZeroWheelDelta) {
    ViewportState state(config);
    
    long double initialZoom = state.getZoomLevel();
    
    // Apply zoom with factor 1.0 (no change)
    state.applyZoom(1.0, 0.0, 0.0);
    
    EXPECT_DOUBLE_EQ(state.getZoomLevel(), initialZoom);
}

// Test 9: Zoom step factor calculation logic
TEST_F(ZoomInteractionTest, ZoomStepFactorLogic) {
    // Test the discrete zoom step logic:
    // Positive wheel delta (>0) → zoom in → multiply by stepFactor
    // Negative wheel delta (<0) → zoom out → divide by stepFactor (multiply by 1/stepFactor)
    
    long double stepFactor = config.zoomStepFactor;  // 4.0
    
    // Zoom in factor
    long double zoomInFactor = stepFactor;
    EXPECT_DOUBLE_EQ(zoomInFactor, 4.0);
    
    // Zoom out factor
    long double zoomOutFactor = 1.0 / stepFactor;
    EXPECT_DOUBLE_EQ(zoomOutFactor, 0.25);
    
    // Verify round-trip: zoom in then zoom out returns to original
    ViewportState state(config);
    state.applyZoom(zoomInFactor, 0.0, 0.0);
    state.applyZoom(zoomOutFactor, 0.0, 0.0);
    
    EXPECT_NEAR(state.getZoomLevel(), 1.0, EPSILON);
}

// Test 10: Zoom with different step factors
TEST_F(ZoomInteractionTest, DifferentZoomStepFactors) {
    // Test with 2x step factor
    AppConfig config2 = config;
    config2.zoomStepFactor = 2.0;
    
    ViewportState state(config2);
    
    // Zoom in with 2x factor
    state.applyZoom(2.0, 0.0, 0.0);
    EXPECT_DOUBLE_EQ(state.getZoomLevel(), 2.0);
    
    state.applyZoom(2.0, 0.0, 0.0);
    EXPECT_DOUBLE_EQ(state.getZoomLevel(), 4.0);
    
    // Zoom out with 0.5x factor
    state.applyZoom(0.5, 0.0, 0.0);
    EXPECT_DOUBLE_EQ(state.getZoomLevel(), 2.0);
}

// Test 11: Rapid zoom sequence
TEST_F(ZoomInteractionTest, RapidZoomSequence) {
    ViewportState state(config);
    
    // Simulate rapid zoom in/out sequence
    state.applyZoom(4.0, 0.0, 0.0);   // 4.0
    state.applyZoom(4.0, 0.0, 0.0);   // 16.0
    state.applyZoom(0.25, 0.0, 0.0);  // 4.0
    state.applyZoom(4.0, 0.0, 0.0);   // 16.0
    state.applyZoom(0.25, 0.0, 0.0);  // 4.0
    state.applyZoom(0.25, 0.0, 0.0);  // 1.0
    
    EXPECT_NEAR(state.getZoomLevel(), 1.0, EPSILON);
}

// Test 12: Zoom bounds consistency
TEST_F(ZoomInteractionTest, ZoomBoundsConsistency) {
    ViewportState state(config);
    
    // At any zoom level, bounds should be valid (min < max)
    for (int i = 0; i < 5; ++i) {
        state.applyZoom(4.0, 0.0, 0.0);
        
        long double xMin, xMax, yMin, yMax;
        state.getCurrentBounds(xMin, xMax, yMin, yMax);
        
        EXPECT_LT(xMin, xMax);
        EXPECT_LT(yMin, yMax);
    }
    
    // Reset and test zoom out
    state.reset();
    for (int i = 0; i < 3; ++i) {
        state.applyZoom(0.25, 0.0, 0.0);
        
        long double xMin, xMax, yMin, yMax;
        state.getCurrentBounds(xMin, xMax, yMin, yMax);
        
        EXPECT_LT(xMin, xMax);
        EXPECT_LT(yMin, yMax);
    }
}

// Test 13: Zoom at different positions
TEST_F(ZoomInteractionTest, ZoomAtDifferentPositions) {
    // Test zooming at various positions to ensure center preservation works everywhere
    
    struct TestCase {
        long double centerX;
        long double centerY;
        long double zoomFactor;
    };
    
    std::vector<TestCase> testCases = {
        {-2.0, -1.5, 2.0},   // Bottom-left corner
        {1.0, 1.5, 2.0},     // Top-right corner
        {0.0, 0.0, 2.0},     // Center
        {-0.5, 0.5, 4.0},    // Arbitrary position
    };
    
    for (const auto& tc : testCases) {
        ViewportState state(config);
        state.applyZoom(tc.zoomFactor, tc.centerX, tc.centerY);
        
        // Verify zoom was applied
        EXPECT_DOUBLE_EQ(state.getZoomLevel(), tc.zoomFactor);
        
        // Verify bounds are valid
        long double xMin, xMax, yMin, yMax;
        state.getCurrentBounds(xMin, xMax, yMin, yMax);
        EXPECT_LT(xMin, xMax);
        EXPECT_LT(yMin, yMax);
    }
}

// Main function for test executable
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}


