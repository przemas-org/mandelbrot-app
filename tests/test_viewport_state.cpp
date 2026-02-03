#include <gtest/gtest.h>
#include "../src/interaction/viewport_state.h"
#include "../src/config.h"
#include <thread>
#include <vector>
#include <cmath>

// Test fixture for ViewportState tests
class ViewportStateTest : public ::testing::Test {
protected:
    // Default test configuration matching DAR-8 requirements
    static constexpr long double INITIAL_X_MIN = -2.0;
    static constexpr long double INITIAL_X_MAX = 1.0;
    static constexpr long double INITIAL_Y_MIN = -1.5;
    static constexpr long double INITIAL_Y_MAX = 1.5;
    static constexpr long double MIN_ZOOM = 0.1;
    static constexpr long double MAX_ZOOM = 100000000000000000.0;
    
    // Tolerance for floating-point comparisons
    static constexpr long double EPSILON = 1e-10;
    static constexpr long double LOOSE_EPSILON = 1e-6;  // For zoom calculations
    
    void SetUp() override {
        config = AppConfig::createDefault();
        state = new ViewportState(config);
    }
    
    void TearDown() override {
        delete state;
    }
    
    AppConfig config;
    ViewportState* state;
};

// ==================== Initialization Tests ====================

TEST_F(ViewportStateTest, InitialStateFromConfig) {
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    EXPECT_DOUBLE_EQ(xMin, INITIAL_X_MIN);
    EXPECT_DOUBLE_EQ(xMax, INITIAL_X_MAX);
    EXPECT_DOUBLE_EQ(yMin, INITIAL_Y_MIN);
    EXPECT_DOUBLE_EQ(yMax, INITIAL_Y_MAX);
    EXPECT_DOUBLE_EQ(state->getZoomLevel(), 1.0);
    EXPECT_EQ(state->getInteractionMode(), InteractionMode::IDLE);
}

TEST_F(ViewportStateTest, InitialBoundsMatchConfig) {
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Verify initial bounds exactly match configuration
    EXPECT_DOUBLE_EQ(xMin, config.initialXMin);
    EXPECT_DOUBLE_EQ(xMax, config.initialXMax);
    EXPECT_DOUBLE_EQ(yMin, config.initialYMin);
    EXPECT_DOUBLE_EQ(yMax, config.initialYMax);
}

TEST_F(ViewportStateTest, InitialPanOffsetIsZero) {
    long double panX, panY;
    state->getPanOffset(panX, panY);
    
    EXPECT_DOUBLE_EQ(panX, 0.0);
    EXPECT_DOUBLE_EQ(panY, 0.0);
}

// ==================== Zoom Tests ====================

TEST_F(ViewportStateTest, BasicZoom2x) {
    // Zoom 2× at viewport center
    long double centerX = (INITIAL_X_MIN + INITIAL_X_MAX) / 2.0;  // -0.5
    long double centerY = (INITIAL_Y_MIN + INITIAL_Y_MAX) / 2.0;  // 0.0
    
    state->applyZoom(2.0, centerX, centerY);
    
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // At 2× zoom, visible range should be halved
    long double expectedRangeX = (INITIAL_X_MAX - INITIAL_X_MIN) / 2.0;  // 1.5
    long double expectedRangeY = (INITIAL_Y_MAX - INITIAL_Y_MIN) / 2.0;  // 1.5
    
    EXPECT_NEAR(xMax - xMin, expectedRangeX, LOOSE_EPSILON);
    EXPECT_NEAR(yMax - yMin, expectedRangeY, LOOSE_EPSILON);
    EXPECT_DOUBLE_EQ(state->getZoomLevel(), 2.0);
    
    // Center should remain at viewport center
    long double newCenterX = (xMin + xMax) / 2.0;
    long double newCenterY = (yMin + yMax) / 2.0;
    EXPECT_NEAR(newCenterX, centerX, LOOSE_EPSILON);
    EXPECT_NEAR(newCenterY, centerY, LOOSE_EPSILON);
}

TEST_F(ViewportStateTest, ZoomPreservesCenterPoint) {
    // Zoom at an off-center point
    long double zoomCenterX = 0.5;   // Near right edge
    long double zoomCenterY = 1.0;   // Near top edge
    
    state->applyZoom(3.0, zoomCenterX, zoomCenterY);
    
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // The zoom center point should be inside the new visible bounds
    EXPECT_GE(zoomCenterX, xMin);
    EXPECT_LE(zoomCenterX, xMax);
    EXPECT_GE(zoomCenterY, yMin);
    EXPECT_LE(zoomCenterY, yMax);
    
    EXPECT_DOUBLE_EQ(state->getZoomLevel(), 3.0);
}

TEST_F(ViewportStateTest, ExtremeZoomLevels) {
    long double centerX = -0.5;
    long double centerY = 0.0;
    
    // Test maximum zoom
    state->applyZoom(MAX_ZOOM, centerX, centerY);
    EXPECT_DOUBLE_EQ(state->getZoomLevel(), MAX_ZOOM);
    
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // At extreme zoom, range should be very small
    long double rangeX = xMax - xMin;
    long double expectedRangeX = (INITIAL_X_MAX - INITIAL_X_MIN) / MAX_ZOOM;
    EXPECT_NEAR(rangeX, expectedRangeX, LOOSE_EPSILON);
    
    // Reset and test minimum zoom
    state->reset();
    state->applyZoom(MIN_ZOOM, centerX, centerY);
    EXPECT_DOUBLE_EQ(state->getZoomLevel(), MIN_ZOOM);
}

TEST_F(ViewportStateTest, ZoomClamping) {
    long double centerX = -0.5;
    long double centerY = 0.0;
    
    // Try to zoom beyond maximum (should clamp)
    state->applyZoom(MAX_ZOOM * 10.0, centerX, centerY);
    EXPECT_DOUBLE_EQ(state->getZoomLevel(), MAX_ZOOM);
    
    // Reset and try to zoom below minimum (should clamp)
    state->reset();
    state->applyZoom(MIN_ZOOM / 10.0, centerX, centerY);
    EXPECT_DOUBLE_EQ(state->getZoomLevel(), MIN_ZOOM);
}

TEST_F(ViewportStateTest, ZoomAtDifferentCenterPositions) {
    // Test zoom at left edge
    state->applyZoom(2.0, INITIAL_X_MIN, 0.0);
    EXPECT_DOUBLE_EQ(state->getZoomLevel(), 2.0);
    
    // Reset and test zoom at right edge
    state->reset();
    state->applyZoom(2.0, INITIAL_X_MAX, 0.0);
    EXPECT_DOUBLE_EQ(state->getZoomLevel(), 2.0);
    
    // Reset and test zoom at corner
    state->reset();
    state->applyZoom(2.0, INITIAL_X_MIN, INITIAL_Y_MAX);
    EXPECT_DOUBLE_EQ(state->getZoomLevel(), 2.0);
}

// ==================== Pan Tests ====================

TEST_F(ViewportStateTest, BasicPan) {
    // Pan right by 0.5 units
    state->applyPan(0.5, 0.0);
    
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Range should remain the same (no zoom)
    long double rangeX = xMax - xMin;
    long double rangeY = yMax - yMin;
    EXPECT_NEAR(rangeX, INITIAL_X_MAX - INITIAL_X_MIN, EPSILON);
    EXPECT_NEAR(rangeY, INITIAL_Y_MAX - INITIAL_Y_MIN, EPSILON);
    
    // Center should have moved
    long double centerX = (xMin + xMax) / 2.0;
    long double initialCenterX = (INITIAL_X_MIN + INITIAL_X_MAX) / 2.0;
    EXPECT_GT(centerX, initialCenterX);
    
    // Verify pan offset
    long double panX, panY;
    state->getPanOffset(panX, panY);
    EXPECT_DOUBLE_EQ(panX, 0.5);
    EXPECT_DOUBLE_EQ(panY, 0.0);
}

TEST_F(ViewportStateTest, PanXAxisBoundaryConstraints) {
    // Try to pan far to the right (beyond initial bounds)
    state->applyPan(10.0, 0.0);
    
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Center should be clamped to initial max X
    long double centerX = (xMin + xMax) / 2.0;
    EXPECT_LE(centerX, INITIAL_X_MAX);
    
    // Reset and try to pan far to the left
    state->reset();
    state->applyPan(-10.0, 0.0);
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Center should be clamped to initial min X
    centerX = (xMin + xMax) / 2.0;
    EXPECT_GE(centerX, INITIAL_X_MIN);
}

TEST_F(ViewportStateTest, PanYAxisBoundaryConstraints) {
    // Try to pan far up (beyond initial bounds)
    state->applyPan(0.0, 10.0);
    
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Center should be clamped to initial max Y
    long double centerY = (yMin + yMax) / 2.0;
    EXPECT_LE(centerY, INITIAL_Y_MAX);
    
    // Reset and try to pan far down
    state->reset();
    state->applyPan(0.0, -10.0);
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Center should be clamped to initial min Y
    centerY = (yMin + yMax) / 2.0;
    EXPECT_GE(centerY, INITIAL_Y_MIN);
}

TEST_F(ViewportStateTest, DiagonalPan) {
    // Pan diagonally
    state->applyPan(0.3, 0.4);
    
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Both centers should have moved
    long double centerX = (xMin + xMax) / 2.0;
    long double centerY = (yMin + yMax) / 2.0;
    long double initialCenterX = (INITIAL_X_MIN + INITIAL_X_MAX) / 2.0;
    long double initialCenterY = (INITIAL_Y_MIN + INITIAL_Y_MAX) / 2.0;
    
    EXPECT_GT(centerX, initialCenterX);
    EXPECT_GT(centerY, initialCenterY);
}

// ==================== Combined Operations Tests ====================

TEST_F(ViewportStateTest, ZoomThenPan) {
    // First zoom 2×
    long double centerX = -0.5;
    long double centerY = 0.0;
    state->applyZoom(2.0, centerX, centerY);
    
    // Then pan
    state->applyPan(0.2, 0.3);
    
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Zoom should still be 2×
    EXPECT_DOUBLE_EQ(state->getZoomLevel(), 2.0);
    
    // Range should be half of initial
    long double rangeX = xMax - xMin;
    long double expectedRangeX = (INITIAL_X_MAX - INITIAL_X_MIN) / 2.0;
    EXPECT_NEAR(rangeX, expectedRangeX, LOOSE_EPSILON);
}

TEST_F(ViewportStateTest, MultipleOperationsSequence) {
    // Complex sequence of operations
    state->applyZoom(2.0, -0.5, 0.0);
    state->applyPan(0.1, 0.2);
    state->applyZoom(1.5, 0.0, 0.5);
    state->applyPan(-0.1, 0.1);
    
    // Should have final zoom of 2.0 * 1.5 = 3.0
    EXPECT_DOUBLE_EQ(state->getZoomLevel(), 3.0);
    
    // Bounds should still be valid
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    EXPECT_LT(xMin, xMax);
    EXPECT_LT(yMin, yMax);
}

TEST_F(ViewportStateTest, ResetAfterComplexTransformations) {
    // Apply complex transformations
    state->applyZoom(5.0, 0.2, 0.8);
    state->applyPan(0.5, -0.3);
    state->applyZoom(2.0, -0.1, 0.2);
    state->setInteractionMode(InteractionMode::ZOOMING);
    
    // Reset
    state->reset();
    
    // Verify complete reset to initial state
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    EXPECT_DOUBLE_EQ(xMin, INITIAL_X_MIN);
    EXPECT_DOUBLE_EQ(xMax, INITIAL_X_MAX);
    EXPECT_DOUBLE_EQ(yMin, INITIAL_Y_MIN);
    EXPECT_DOUBLE_EQ(yMax, INITIAL_Y_MAX);
    EXPECT_DOUBLE_EQ(state->getZoomLevel(), 1.0);
    EXPECT_EQ(state->getInteractionMode(), InteractionMode::IDLE);
    
    long double panX, panY;
    state->getPanOffset(panX, panY);
    EXPECT_DOUBLE_EQ(panX, 0.0);
    EXPECT_DOUBLE_EQ(panY, 0.0);
}

// ==================== Thread Safety Tests ====================

TEST_F(ViewportStateTest, ConcurrentReads) {
    // Multiple threads reading state concurrently
    const int NUM_THREADS = 10;
    const int NUM_READS = 1000;
    std::vector<std::thread> threads;
    
    for (int i = 0; i < NUM_THREADS; ++i) {
        threads.emplace_back([this]() {
            for (int j = 0; j < NUM_READS; ++j) {
                long double xMin, xMax, yMin, yMax;
                state->getCurrentBounds(xMin, xMax, yMin, yMax);
                long double zoom = state->getZoomLevel();
                InteractionMode mode = state->getInteractionMode();
                
                // Verify consistency
                EXPECT_LT(xMin, xMax);
                EXPECT_LT(yMin, yMax);
                EXPECT_GT(zoom, 0.0);
                (void)mode;  // Suppress unused warning
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
}

TEST_F(ViewportStateTest, ConcurrentWrites) {
    // Multiple threads writing state concurrently
    const int NUM_THREADS = 5;
    const int NUM_WRITES = 100;
    std::vector<std::thread> threads;
    
    for (int i = 0; i < NUM_THREADS; ++i) {
        threads.emplace_back([this, i]() {
            for (int j = 0; j < NUM_WRITES; ++j) {
                if (i % 2 == 0) {
                    state->applyZoom(1.1, -0.5, 0.0);
                } else {
                    state->applyPan(0.01, 0.01);
                }
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    // State should still be valid after concurrent modifications
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    EXPECT_LT(xMin, xMax);
    EXPECT_LT(yMin, yMax);
}

TEST_F(ViewportStateTest, MixedConcurrentReadWrite) {
    // Mix of read and write operations
    const int NUM_READERS = 5;
    const int NUM_WRITERS = 3;
    const int NUM_OPS = 500;
    std::vector<std::thread> threads;
    
    // Reader threads
    for (int i = 0; i < NUM_READERS; ++i) {
        threads.emplace_back([this]() {
            for (int j = 0; j < NUM_OPS; ++j) {
                long double xMin, xMax, yMin, yMax;
                state->getCurrentBounds(xMin, xMax, yMin, yMax);
                EXPECT_LT(xMin, xMax);
                EXPECT_LT(yMin, yMax);
            }
        });
    }
    
    // Writer threads
    for (int i = 0; i < NUM_WRITERS; ++i) {
        threads.emplace_back([this, i]() {
            for (int j = 0; j < NUM_OPS; ++j) {
                if ((i + j) % 3 == 0) {
                    state->applyZoom(1.05, 0.0, 0.0);
                } else if ((i + j) % 3 == 1) {
                    state->applyPan(0.005, 0.005);
                } else {
                    state->setInteractionMode(
                        j % 2 == 0 ? InteractionMode::IDLE : InteractionMode::ZOOMING
                    );
                }
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
}

// ==================== Interaction Mode Tests ====================

TEST_F(ViewportStateTest, InteractionModeTransitions) {
    // Test mode transitions
    EXPECT_EQ(state->getInteractionMode(), InteractionMode::IDLE);
    
    state->setInteractionMode(InteractionMode::ZOOMING);
    EXPECT_EQ(state->getInteractionMode(), InteractionMode::ZOOMING);
    
    state->setInteractionMode(InteractionMode::PANNING);
    EXPECT_EQ(state->getInteractionMode(), InteractionMode::PANNING);
    
    state->setInteractionMode(InteractionMode::IDLE);
    EXPECT_EQ(state->getInteractionMode(), InteractionMode::IDLE);
}

TEST_F(ViewportStateTest, InteractionModePersistence) {
    // Mode should persist across zoom/pan operations
    state->setInteractionMode(InteractionMode::ZOOMING);
    state->applyZoom(2.0, -0.5, 0.0);
    EXPECT_EQ(state->getInteractionMode(), InteractionMode::ZOOMING);
    
    state->setInteractionMode(InteractionMode::PANNING);
    state->applyPan(0.1, 0.2);
    EXPECT_EQ(state->getInteractionMode(), InteractionMode::PANNING);
    
    // Reset should return to IDLE
    state->reset();
    EXPECT_EQ(state->getInteractionMode(), InteractionMode::IDLE);
}

// ==================== Edge Cases ====================

TEST_F(ViewportStateTest, PanAtZoomBoundaries) {
    // Pan at maximum zoom
    state->applyZoom(MAX_ZOOM, -0.5, 0.0);
    state->applyPan(0.1, 0.1);
    
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    EXPECT_LT(xMin, xMax);
    EXPECT_LT(yMin, yMax);
    
    // Pan at minimum zoom
    state->reset();
    state->applyZoom(MIN_ZOOM, -0.5, 0.0);
    state->applyPan(0.1, 0.1);
    
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    EXPECT_LT(xMin, xMax);
    EXPECT_LT(yMin, yMax);
}

TEST_F(ViewportStateTest, ResetVerification) {
    // Modify state in every possible way
    state->applyZoom(7.5, 0.3, 0.9);
    state->applyPan(0.8, -0.6);
    state->setInteractionMode(InteractionMode::PANNING);
    
    // Reset
    state->reset();
    
    // Verify all aspects are reset
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    EXPECT_DOUBLE_EQ(xMin, INITIAL_X_MIN);
    EXPECT_DOUBLE_EQ(xMax, INITIAL_X_MAX);
    EXPECT_DOUBLE_EQ(yMin, INITIAL_Y_MIN);
    EXPECT_DOUBLE_EQ(yMax, INITIAL_Y_MAX);
    EXPECT_DOUBLE_EQ(state->getZoomLevel(), 1.0);
    EXPECT_EQ(state->getInteractionMode(), InteractionMode::IDLE);
    
    long double panX, panY;
    state->getPanOffset(panX, panY);
    EXPECT_DOUBLE_EQ(panX, 0.0);
    EXPECT_DOUBLE_EQ(panY, 0.0);
}

TEST_F(ViewportStateTest, HighPrecisionAtExtremeZoom) {
    // Test precision at extreme zoom levels
    long double centerX = 0.123456789;
    long double centerY = 0.987654321;
    
    state->applyZoom(10000.0, centerX, centerY);
    
    long double xMin, xMax, yMin, yMax;
    state->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Range should be very small
    long double rangeX = xMax - xMin;
    long double rangeY = yMax - yMin;
    
    EXPECT_LT(rangeX, 0.001);
    EXPECT_LT(rangeY, 0.001);
    EXPECT_GT(rangeX, 0.0);
    EXPECT_GT(rangeY, 0.0);
    
    // Verify zoom center is within bounds
    EXPECT_GE(centerX, xMin);
    EXPECT_LE(centerX, xMax);
    EXPECT_GE(centerY, yMin);
    EXPECT_LE(centerY, yMax);
}

// ==================== Main ====================

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

