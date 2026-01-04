#include <gtest/gtest.h>
#include "../src/interaction/viewport_state.h"
#include "../src/rendering/coordinate_mapper.h"
#include "../src/config.h"
#include <cmath>

// Test fixture for pan interaction tests
class PanInteractionTest : public ::testing::Test {
protected:
    // Default test configuration matching DAR requirements
    static constexpr long double INITIAL_X_MIN = -2.0;
    static constexpr long double INITIAL_X_MAX = 1.0;
    static constexpr long double INITIAL_Y_MIN = -1.5;
    static constexpr long double INITIAL_Y_MAX = 1.5;
    static constexpr int VIEWPORT_WIDTH = 800;
    static constexpr int VIEWPORT_HEIGHT = 800;
    
    // Tolerance for floating-point comparisons
    static constexpr long double EPSILON = 1e-10;
    static constexpr long double LOOSE_EPSILON = 1e-6;
    
    void SetUp() override {
        config = AppConfig::createDefault();
        state = new ViewportState(config);
        mapper = new CoordinateMapper(INITIAL_X_MIN, INITIAL_X_MAX,
                                       INITIAL_Y_MIN, INITIAL_Y_MAX,
                                       VIEWPORT_WIDTH, VIEWPORT_HEIGHT);
    }
    
    void TearDown() override {
        delete state;
        delete mapper;
    }
    
    AppConfig config;
    ViewportState* state;
    CoordinateMapper* mapper;
};

// ==================== Basic Pan Operations ====================

// Test 1: Pan right (positive X delta)
TEST_F(PanInteractionTest, PanRight) {
    // Get initial bounds
    long double xMin1, xMax1, yMin1, yMax1;
    state->getCurrentBounds(xMin1, xMax1, yMin1, yMax1);
    
    // Apply pan to the right (positive X delta)
    long double panDelta = 0.5;
    state->applyPan(panDelta, 0.0);
    
    // Get new bounds
    long double xMin2, xMax2, yMin2, yMax2;
    state->getCurrentBounds(xMin2, xMax2, yMin2, yMax2);
    
    // X bounds should shift right (increase)
    EXPECT_GT(xMin2, xMin1);
    EXPECT_GT(xMax2, xMax1);
    
    // Y bounds should remain unchanged
    EXPECT_DOUBLE_EQ(yMin2, yMin1);
    EXPECT_DOUBLE_EQ(yMax2, yMax1);
    
    // Range should remain the same
    EXPECT_NEAR(xMax2 - xMin2, xMax1 - xMin1, LOOSE_EPSILON);
}

// Test 2: Pan down (negative Y delta)
TEST_F(PanInteractionTest, PanDown) {
    // Get initial bounds
    long double xMin1, xMax1, yMin1, yMax1;
    state->getCurrentBounds(xMin1, xMax1, yMin1, yMax1);
    
    // Apply pan downward (negative Y delta)
    long double panDelta = -0.5;
    state->applyPan(0.0, panDelta);
    
    // Get new bounds
    long double xMin2, xMax2, yMin2, yMax2;
    state->getCurrentBounds(xMin2, xMax2, yMin2, yMax2);
    
    // Y bounds should shift down (decrease)
    EXPECT_LT(yMin2, yMin1);
    EXPECT_LT(yMax2, yMax1);
    
    // X bounds should remain unchanged
    EXPECT_DOUBLE_EQ(xMin2, xMin1);
    EXPECT_DOUBLE_EQ(xMax2, xMax1);
    
    // Range should remain the same
    EXPECT_NEAR(yMax2 - yMin2, yMax1 - yMin1, LOOSE_EPSILON);
}

// Test 3: Pan diagonal (both X and Y)
TEST_F(PanInteractionTest, PanDiagonal) {
    // Get initial bounds
    long double xMin1, xMax1, yMin1, yMax1;
    state->getCurrentBounds(xMin1, xMax1, yMin1, yMax1);
    
    // Apply diagonal pan
    long double panX = 0.3;
    long double panY = 0.4;
    state->applyPan(panX, panY);
    
    // Get new bounds
    long double xMin2, xMax2, yMin2, yMax2;
    state->getCurrentBounds(xMin2, xMax2, yMin2, yMax2);
    
    // Both X and Y bounds should shift
    EXPECT_GT(xMin2, xMin1);
    EXPECT_GT(xMax2, xMax1);
    EXPECT_GT(yMin2, yMin1);
    EXPECT_GT(yMax2, yMax1);
    
    // Ranges should remain the same
    EXPECT_NEAR(xMax2 - xMin2, xMax1 - xMin1, LOOSE_EPSILON);
    EXPECT_NEAR(yMax2 - yMin2, yMax1 - yMin1, LOOSE_EPSILON);
}

// ==================== Boundary Constraints ====================

// Test 4: Pan beyond left boundary (X min)
TEST_F(PanInteractionTest, PanBeyondLeftBoundary) {
    // Try to pan far left (negative X)
    state->applyPan(-10.0, 0.0);
    
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Center should be clamped to initial X min
    long double centerX = (xMin + xMax) / 2.0;
    EXPECT_GE(centerX, INITIAL_X_MIN);
}

// Test 5: Pan beyond right boundary (X max)
TEST_F(PanInteractionTest, PanBeyondRightBoundary) {
    // Try to pan far right (positive X)
    state->applyPan(10.0, 0.0);
    
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Center should be clamped to initial X max
    long double centerX = (xMin + xMax) / 2.0;
    EXPECT_LE(centerX, INITIAL_X_MAX);
}

// Test 6: Pan beyond bottom boundary (Y min)
TEST_F(PanInteractionTest, PanBeyondBottomBoundary) {
    // Try to pan far down (negative Y)
    state->applyPan(0.0, -10.0);
    
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Center should be clamped to initial Y min
    long double centerY = (yMin + yMax) / 2.0;
    EXPECT_GE(centerY, INITIAL_Y_MIN);
}

// Test 7: Pan beyond top boundary (Y max)
TEST_F(PanInteractionTest, PanBeyondTopBoundary) {
    // Try to pan far up (positive Y)
    state->applyPan(0.0, 10.0);
    
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Center should be clamped to initial Y max
    long double centerY = (yMin + yMax) / 2.0;
    EXPECT_LE(centerY, INITIAL_Y_MAX);
}

// ==================== Pan with Zoom ====================

// Test 8: Pan at 2× zoom (smaller world delta per screen pixel)
TEST_F(PanInteractionTest, PanAt2xZoom) {
    // Zoom to 2×
    long double centerX = (INITIAL_X_MIN + INITIAL_X_MAX) / 2.0;
    long double centerY = (INITIAL_Y_MIN + INITIAL_Y_MAX) / 2.0;
    state->applyZoom(2.0, centerX, centerY);
    
    // Get bounds at 2× zoom
    long double xMin1, xMax1, yMin1, yMax1;
    state->getCurrentBounds(xMin1, xMax1, yMin1, yMax1);
    
    // Apply pan
    long double panDelta = 0.5;
    state->applyPan(panDelta, 0.0);
    
    // Get new bounds
    long double xMin2, xMax2, yMin2, yMax2;
    state->getCurrentBounds(xMin2, xMax2, yMin2, yMax2);
    
    // Verify pan occurred
    EXPECT_GT(xMin2, xMin1);
    EXPECT_GT(xMax2, xMax1);
    
    // Range should still be half of initial (2× zoom)
    long double expectedRange = (INITIAL_X_MAX - INITIAL_X_MIN) / 2.0;
    EXPECT_NEAR(xMax2 - xMin2, expectedRange, LOOSE_EPSILON);
}

// Test 9: Pan at 0.5× zoom (larger world delta per screen pixel)
TEST_F(PanInteractionTest, PanAt05xZoom) {
    // Zoom to 0.5×
    long double centerX = (INITIAL_X_MIN + INITIAL_X_MAX) / 2.0;
    long double centerY = (INITIAL_Y_MIN + INITIAL_Y_MAX) / 2.0;
    state->applyZoom(0.5, centerX, centerY);
    
    // Get bounds at 0.5× zoom
    long double xMin1, xMax1, yMin1, yMax1;
    state->getCurrentBounds(xMin1, xMax1, yMin1, yMax1);
    
    // Apply pan
    long double panDelta = 0.2;
    state->applyPan(panDelta, 0.0);
    
    // Get new bounds
    long double xMin2, xMax2, yMin2, yMax2;
    state->getCurrentBounds(xMin2, xMax2, yMin2, yMax2);
    
    // Verify pan occurred
    EXPECT_GT(xMin2, xMin1);
    EXPECT_GT(xMax2, xMax1);
    
    // Range should be long double the initial (0.5× zoom)
    long double expectedRange = (INITIAL_X_MAX - INITIAL_X_MIN) / 0.5;
    EXPECT_NEAR(xMax2 - xMin2, expectedRange, LOOSE_EPSILON);
}

// Test 10: Pan at 10× zoom (precise small movements)
TEST_F(PanInteractionTest, PanAt10xZoom) {
    // Zoom to 10×
    long double centerX = (INITIAL_X_MIN + INITIAL_X_MAX) / 2.0;
    long double centerY = (INITIAL_Y_MIN + INITIAL_Y_MAX) / 2.0;
    state->applyZoom(10.0, centerX, centerY);
    
    // Get bounds at 10× zoom
    long double xMin1, xMax1, yMin1, yMax1;
    state->getCurrentBounds(xMin1, xMax1, yMin1, yMax1);
    
    // Apply small pan
    long double panDelta = 0.01;
    state->applyPan(panDelta, 0.0);
    
    // Get new bounds
    long double xMin2, xMax2, yMin2, yMax2;
    state->getCurrentBounds(xMin2, xMax2, yMin2, yMax2);
    
    // Verify pan occurred even with small delta
    EXPECT_GT(xMin2, xMin1);
    
    // Range should be 1/10th of initial (10× zoom)
    long double expectedRange = (INITIAL_X_MAX - INITIAL_X_MIN) / 10.0;
    EXPECT_NEAR(xMax2 - xMin2, expectedRange, LOOSE_EPSILON);
}

// ==================== Edge Cases ====================

// Test 11: Multiple successive pans (accumulation)
TEST_F(PanInteractionTest, MultipleSuccessivePans) {
    // Get initial bounds
    long double xMin1, xMax1, yMin1, yMax1;
    state->getCurrentBounds(xMin1, xMax1, yMin1, yMax1);
    
    // Apply multiple small pans
    for (int i = 0; i < 5; ++i) {
        state->applyPan(0.1, 0.1);
    }
    
    // Get final bounds
    long double xMin2, xMax2, yMin2, yMax2;
    state->getCurrentBounds(xMin2, xMax2, yMin2, yMax2);
    
    // Bounds should have shifted significantly
    EXPECT_GT(xMin2, xMin1);
    EXPECT_GT(yMin2, yMin1);
    
    // Range should remain the same
    EXPECT_NEAR(xMax2 - xMin2, xMax1 - xMin1, LOOSE_EPSILON);
    EXPECT_NEAR(yMax2 - yMin2, yMax1 - yMin1, LOOSE_EPSILON);
}

// Test 12: Pan then zoom (interaction with zoom state)
TEST_F(PanInteractionTest, PanThenZoom) {
    // Apply pan first
    state->applyPan(0.5, 0.5);
    
    long double xMin1, xMax1, yMin1, yMax1;
    state->getCurrentBounds(xMin1, xMax1, yMin1, yMax1);
    long double centerX1 = (xMin1 + xMax1) / 2.0;
    long double centerY1 = (yMin1 + yMax1) / 2.0;
    
    // Then apply zoom at center
    state->applyZoom(2.0, centerX1, centerY1);
    
    long double xMin2, xMax2, yMin2, yMax2;
    state->getCurrentBounds(xMin2, xMax2, yMin2, yMax2);
    
    // Zoom level should be 2×
    EXPECT_DOUBLE_EQ(state->getZoomLevel(), 2.0);
    
    // Range should be halved due to zoom
    long double expectedRangeX = (INITIAL_X_MAX - INITIAL_X_MIN) / 2.0;
    long double expectedRangeY = (INITIAL_Y_MAX - INITIAL_Y_MIN) / 2.0;
    EXPECT_NEAR(xMax2 - xMin2, expectedRangeX, LOOSE_EPSILON);
    EXPECT_NEAR(yMax2 - yMin2, expectedRangeY, LOOSE_EPSILON);
}

// Test 13: Rapid pan direction changes
TEST_F(PanInteractionTest, RapidPanDirectionChanges) {
    // Get initial bounds
    long double xMin1, xMax1, yMin1, yMax1;
    state->getCurrentBounds(xMin1, xMax1, yMin1, yMax1);
    
    // Pan right, then left, then right, then left
    state->applyPan(0.3, 0.0);
    state->applyPan(-0.3, 0.0);
    state->applyPan(0.3, 0.0);
    state->applyPan(-0.3, 0.0);
    
    // Get final bounds
    long double xMin2, xMax2, yMin2, yMax2;
    state->getCurrentBounds(xMin2, xMax2, yMin2, yMax2);
    
    // Should be back near initial position (with potential floating-point error)
    EXPECT_NEAR(xMin2, xMin1, LOOSE_EPSILON);
    EXPECT_NEAR(xMax2, xMax1, LOOSE_EPSILON);
    
    // Range should remain the same
    EXPECT_NEAR(xMax2 - xMin2, xMax1 - xMin1, LOOSE_EPSILON);
}

// ==================== State Management ====================

// Test 14: Interaction mode transitions (IDLE → PANNING → IDLE)
TEST_F(PanInteractionTest, InteractionModeTransitions) {
    // Initial mode should be IDLE
    EXPECT_EQ(state->getInteractionMode(), InteractionMode::IDLE);
    
    // Simulate starting pan
    state->setInteractionMode(InteractionMode::PANNING);
    EXPECT_EQ(state->getInteractionMode(), InteractionMode::PANNING);
    
    // Apply pan while in PANNING mode
    state->applyPan(0.5, 0.5);
    EXPECT_EQ(state->getInteractionMode(), InteractionMode::PANNING);
    
    // Simulate ending pan
    state->setInteractionMode(InteractionMode::IDLE);
    EXPECT_EQ(state->getInteractionMode(), InteractionMode::IDLE);
}

// Test 15: Pan offset calculation correctness
TEST_F(PanInteractionTest, PanOffsetCalculation) {
    // Initial pan offset should be zero
    long double panX1, panY1;
    state->getPanOffset(panX1, panY1);
    EXPECT_DOUBLE_EQ(panX1, 0.0);
    EXPECT_DOUBLE_EQ(panY1, 0.0);
    
    // Apply known pan
    long double deltaX = 0.5;
    long double deltaY = 0.3;
    state->applyPan(deltaX, deltaY);
    
    // Pan offset should reflect the delta (within constraints)
    long double panX2, panY2;
    state->getPanOffset(panX2, panY2);
    
    // Note: Pan offset may be constrained by boundaries
    // At minimum, pan offset should have changed
    EXPECT_TRUE(panX2 != 0.0 || panY2 != 0.0);
}

// Test 16: CoordinateMapper integration with pan
TEST_F(PanInteractionTest, CoordinateMapperIntegration) {
    // Apply pan to ViewportState
    state->applyPan(0.5, 0.5);
    
    // Get pan offset from ViewportState
    long double panX, panY;
    state->getPanOffset(panX, panY);
    
    // Synchronize CoordinateMapper
    mapper->setPan(panX, panY);
    
    // Get bounds from both
    long double stateXMin, stateXMax, stateYMin, stateYMax;
    state->getCurrentBounds(stateXMin, stateXMax, stateYMin, stateYMax);
    
    long double mapperXMin, mapperXMax, mapperYMin, mapperYMax;
    mapper->getCurrentBounds(mapperXMin, mapperXMax, mapperYMin, mapperYMax);
    
    // Bounds should match after synchronization
    EXPECT_NEAR(stateXMin, mapperXMin, LOOSE_EPSILON);
    EXPECT_NEAR(stateXMax, mapperXMax, LOOSE_EPSILON);
    EXPECT_NEAR(stateYMin, mapperYMin, LOOSE_EPSILON);
    EXPECT_NEAR(stateYMax, mapperYMax, LOOSE_EPSILON);
}

