#include <gtest/gtest.h>
#include "../src/data/data_refresh_manager.h"
#include "../src/interaction/viewport_state.h"
#include "../src/config.h"
#include <QApplication>
#include <QCoreApplication>
#include <thread>
#include <atomic>
#include <chrono>

// Test fixture for DataRefreshManager tests
class DataRefreshManagerTest : public ::testing::Test {
protected:
    // Tolerance for floating-point comparisons
    static constexpr long double EPSILON = 1e-10;
    
    void SetUp() override {
        // Qt requires QApplication instance for QTimer/QObject
        if (!QApplication::instance()) {
            static int argc = 1;
            static char* argv[] = {const_cast<char*>("test")};
            app = new QApplication(argc, argv);
        }
        
        // Create test configuration with short delay for faster tests
        config = AppConfig::createDefault();
        config.refreshDelayMs = 100;  // 100ms delay for testing (faster than default 1500ms)
        
        // Create ViewportState
        viewportState = new ViewportState(config);
        
        // Create DataRefreshManager
        refreshManager = new DataRefreshManager(viewportState, config);
        
        // Connect signal to test spy
        signalEmitted = false;
        signalEmitCount = 0;
        lastXMin = 0.0; lastXMax = 0.0;
        lastYMin = 0.0; lastYMax = 0.0;
        
        QObject::connect(refreshManager, &DataRefreshManager::refreshRequested,
            [this](long double xMin, long double xMax, long double yMin, long double yMax) {
                signalEmitted = true;
                signalEmitCount++;
                lastXMin = xMin; lastXMax = xMax;
                lastYMin = yMin; lastYMax = yMax;
            });
    }
    
    void TearDown() override {
        delete refreshManager;
        delete viewportState;
        // Don't delete app - it's shared across tests
    }
    
    // Helper to wait for timer events to process
    void processEvents(int milliseconds = 0) {
        if (milliseconds > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
        }
        QCoreApplication::processEvents();
    }
    
    QApplication* app;
    AppConfig config;
    ViewportState* viewportState;
    DataRefreshManager* refreshManager;
    bool signalEmitted;
    int signalEmitCount;
    long double lastXMin, lastXMax, lastYMin, lastYMax;
};

// ==================== Initialization Tests ====================

TEST_F(DataRefreshManagerTest, InitialStateNoPendingRefresh) {
    // After construction, no refresh should be pending
    EXPECT_FALSE(refreshManager->hasPendingRefresh());
    EXPECT_FALSE(signalEmitted);
    EXPECT_EQ(signalEmitCount, 0);
}

TEST_F(DataRefreshManagerTest, ConfiguredDelayFromAppConfig) {
    // Verify delay is read from config
    // We can't directly access m_delayMs, but we can test behavior
    refreshManager->resetTimer();
    EXPECT_TRUE(refreshManager->hasPendingRefresh());
    
    // Wait less than delay - signal should NOT emit
    processEvents(50);  // Wait 50ms (delay is 100ms)
    EXPECT_FALSE(signalEmitted);
    
    // Wait remaining time - signal should emit
    processEvents(60);  // Wait additional 60ms (total >100ms)
    EXPECT_TRUE(signalEmitted);
}

// ==================== Timer Reset Tests ====================

TEST_F(DataRefreshManagerTest, ResetTimerStartsPendingRefresh) {
    // Initially no pending refresh
    EXPECT_FALSE(refreshManager->hasPendingRefresh());
    
    // Reset timer should mark refresh as pending
    refreshManager->resetTimer();
    EXPECT_TRUE(refreshManager->hasPendingRefresh());
}

TEST_F(DataRefreshManagerTest, ResetTimerCancelsPreviousTimer) {
    // Start first timer
    refreshManager->resetTimer();
    processEvents(50);  // Wait 50ms (halfway through 100ms delay)
    EXPECT_FALSE(signalEmitted);
    
    // Reset timer again (should cancel first timer and start new one)
    refreshManager->resetTimer();
    processEvents(50);  // Wait another 50ms
    
    // Signal should NOT have emitted yet (new timer still counting)
    EXPECT_FALSE(signalEmitted);
    
    // Wait remaining time for new timer
    processEvents(60);
    EXPECT_TRUE(signalEmitted);
    EXPECT_EQ(signalEmitCount, 1);  // Only one signal emitted
}

TEST_F(DataRefreshManagerTest, ResetTimerDelaysRefresh) {
    // Multiple rapid resets should delay refresh
    for (int i = 0; i < 5; ++i) {
        refreshManager->resetTimer();
        processEvents(30);  // Wait 30ms between resets (< 100ms delay)
        EXPECT_FALSE(signalEmitted);  // No signal yet
    }
    
    // Now wait for full delay without resetting
    processEvents(120);
    EXPECT_TRUE(signalEmitted);
    EXPECT_EQ(signalEmitCount, 1);  // Only one signal after all resets
}

// ==================== Timer Expiration Tests ====================

TEST_F(DataRefreshManagerTest, TimerExpirationEmitsSignal) {
    // Reset timer
    refreshManager->resetTimer();
    EXPECT_FALSE(signalEmitted);
    
    // Wait for timer to expire
    processEvents(120);
    
    // Signal should have been emitted
    EXPECT_TRUE(signalEmitted);
    EXPECT_EQ(signalEmitCount, 1);
}

TEST_F(DataRefreshManagerTest, TimerExpirationClearsPendingFlag) {
    // Reset timer
    refreshManager->resetTimer();
    EXPECT_TRUE(refreshManager->hasPendingRefresh());
    
    // Wait for timer to expire
    processEvents(120);
    
    // Pending flag should be cleared
    EXPECT_FALSE(refreshManager->hasPendingRefresh());
}

// ==================== Cancel Tests ====================

TEST_F(DataRefreshManagerTest, CancelPendingRefreshStopsTimer) {
    // Start timer
    refreshManager->resetTimer();
    EXPECT_TRUE(refreshManager->hasPendingRefresh());
    
    // Wait partway through delay
    processEvents(50);
    EXPECT_FALSE(signalEmitted);
    
    // Cancel pending refresh
    refreshManager->cancelPendingRefresh();
    EXPECT_FALSE(refreshManager->hasPendingRefresh());
    
    // Wait past original delay time
    processEvents(100);
    
    // Signal should NOT have been emitted
    EXPECT_FALSE(signalEmitted);
    EXPECT_EQ(signalEmitCount, 0);
}

TEST_F(DataRefreshManagerTest, CancelWithNoPendingRefresh) {
    // Cancel when no timer is running (should be no-op)
    EXPECT_FALSE(refreshManager->hasPendingRefresh());
    
    refreshManager->cancelPendingRefresh();
    
    // Should still be no pending refresh
    EXPECT_FALSE(refreshManager->hasPendingRefresh());
    EXPECT_FALSE(signalEmitted);
}

// ==================== Trigger Immediate Refresh ====================

TEST_F(DataRefreshManagerTest, TriggerRefreshImmediatelyEmitsSignal) {
    // Trigger immediate refresh
    refreshManager->triggerRefresh();
    
    // Process pending events (signal emission may be queued)
    processEvents(10);
    
    // Signal should have been emitted immediately
    EXPECT_TRUE(signalEmitted);
    EXPECT_EQ(signalEmitCount, 1);
    EXPECT_FALSE(refreshManager->hasPendingRefresh());
}

TEST_F(DataRefreshManagerTest, TriggerRefreshCancelsPendingTimer) {
    // Start timer
    refreshManager->resetTimer();
    EXPECT_TRUE(refreshManager->hasPendingRefresh());
    
    // Wait partway
    processEvents(50);
    EXPECT_FALSE(signalEmitted);
    
    // Trigger immediate refresh
    refreshManager->triggerRefresh();
    processEvents(10);
    
    // Signal should have emitted immediately
    EXPECT_TRUE(signalEmitted);
    EXPECT_EQ(signalEmitCount, 1);
    EXPECT_FALSE(refreshManager->hasPendingRefresh());
    
    // Wait past original delay
    processEvents(100);
    
    // Should still be only one signal (timer was cancelled)
    EXPECT_EQ(signalEmitCount, 1);
}

// ==================== Viewport Bounds Tests ====================

TEST_F(DataRefreshManagerTest, EmittedBoundsMatchViewportState) {
    // Get expected bounds from ViewportState
    long double expectedXMin, expectedXMax, expectedYMin, expectedYMax;
    viewportState->getCurrentBounds(expectedXMin, expectedXMax, expectedYMin, expectedYMax);
    
    // Trigger refresh
    refreshManager->triggerRefresh();
    processEvents(10);
    
    // Emitted bounds should match ViewportState
    EXPECT_DOUBLE_EQ(lastXMin, expectedXMin);
    EXPECT_DOUBLE_EQ(lastXMax, expectedXMax);
    EXPECT_DOUBLE_EQ(lastYMin, expectedYMin);
    EXPECT_DOUBLE_EQ(lastYMax, expectedYMax);
}

TEST_F(DataRefreshManagerTest, BoundsUpdateBetweenResets) {
    // Reset timer
    refreshManager->resetTimer();
    processEvents(50);
    
    // Modify viewport state (zoom in)
    viewportState->applyZoom(2.0, 0.0, 0.0);
    
    // Get new bounds
    long double expectedXMin, expectedXMax, expectedYMin, expectedYMax;
    viewportState->getCurrentBounds(expectedXMin, expectedXMax, expectedYMin, expectedYMax);
    
    // Wait for timer to expire
    processEvents(70);
    
    // Emitted bounds should match NEW state (not state at reset time)
    EXPECT_DOUBLE_EQ(lastXMin, expectedXMin);
    EXPECT_DOUBLE_EQ(lastXMax, expectedXMax);
    EXPECT_DOUBLE_EQ(lastYMin, expectedYMin);
    EXPECT_DOUBLE_EQ(lastYMax, expectedYMax);
}

// ==================== Thread Safety Tests ====================

TEST_F(DataRefreshManagerTest, ConcurrentResetCalls) {
    // Test that multiple rapid resets from same thread work correctly
    // (QTimer must be used from the thread it was created in)
    for (int i = 0; i < 50; ++i) {
        refreshManager->resetTimer();
        processEvents(5);  // Small delay between resets
    }
    
    // Should have pending refresh
    EXPECT_TRUE(refreshManager->hasPendingRefresh());
    
    // Wait for timer and verify exactly one signal
    processEvents(120);
    EXPECT_EQ(signalEmitCount, 1);
}

TEST_F(DataRefreshManagerTest, ConcurrentCancelAndReset) {
    // Test rapid cancel and reset operations from same thread
    // (QTimer must be used from the thread it was created in)
    for (int i = 0; i < 20; ++i) {
        refreshManager->resetTimer();
        processEvents(5);
        refreshManager->cancelPendingRefresh();
        processEvents(5);
    }
    
    // No crashes or undefined behavior - test passes if we get here
    EXPECT_FALSE(refreshManager->hasPendingRefresh());
    EXPECT_EQ(signalEmitCount, 0);
}

// ==================== Integration with Interaction ====================

TEST_F(DataRefreshManagerTest, RapidZoomSequenceOnlyOneRefresh) {
    // Simulate rapid zoom interactions
    for (int i = 0; i < 10; ++i) {
        // Apply zoom
        viewportState->applyZoom(1.1, 0.0, 0.0);
        
        // Reset timer (as ViewportRenderer would do)
        refreshManager->resetTimer();
        
        // Short delay between zooms
        processEvents(20);
    }
    
    // During rapid zooming, no signal should have emitted
    EXPECT_EQ(signalEmitCount, 0);
    
    // Wait for timer to expire after zooming stops
    processEvents(120);
    
    // Should have exactly one signal
    EXPECT_EQ(signalEmitCount, 1);
    EXPECT_TRUE(signalEmitted);
}

TEST_F(DataRefreshManagerTest, ZoomThenPanSequenceDebounce) {
    // Simulate zoom
    viewportState->applyZoom(2.0, 0.0, 0.0);
    refreshManager->resetTimer();
    processEvents(50);
    
    // No signal yet
    EXPECT_EQ(signalEmitCount, 0);
    
    // Simulate pan
    viewportState->applyPan(0.1, 0.1);
    refreshManager->resetTimer();
    processEvents(50);
    
    // Still no signal (timer keeps resetting)
    EXPECT_EQ(signalEmitCount, 0);
    
    // Another pan
    viewportState->applyPan(0.1, 0.1);
    refreshManager->resetTimer();
    
    // Wait for timer to expire
    processEvents(120);
    
    // Should have exactly one signal after all interactions stop
    EXPECT_EQ(signalEmitCount, 1);
    EXPECT_TRUE(signalEmitted);
    
    // Verify bounds reflect final state
    long double expectedXMin, expectedXMax, expectedYMin, expectedYMax;
    viewportState->getCurrentBounds(expectedXMin, expectedXMax, expectedYMin, expectedYMax);
    EXPECT_DOUBLE_EQ(lastXMin, expectedXMin);
    EXPECT_DOUBLE_EQ(lastXMax, expectedXMax);
    EXPECT_DOUBLE_EQ(lastYMin, expectedYMin);
    EXPECT_DOUBLE_EQ(lastYMax, expectedYMax);
}

// ==================== Edge Cases ====================

TEST_F(DataRefreshManagerTest, MultipleTriggersInSequence) {
    // Trigger multiple immediate refreshes in sequence
    refreshManager->triggerRefresh();
    processEvents(10);
    EXPECT_EQ(signalEmitCount, 1);
    
    refreshManager->triggerRefresh();
    processEvents(10);
    EXPECT_EQ(signalEmitCount, 2);
    
    refreshManager->triggerRefresh();
    processEvents(10);
    EXPECT_EQ(signalEmitCount, 3);
}

TEST_F(DataRefreshManagerTest, ResetAfterTimerExpires) {
    // Reset and wait for expiration
    refreshManager->resetTimer();
    processEvents(120);
    EXPECT_EQ(signalEmitCount, 1);
    
    // Reset again after expiration
    refreshManager->resetTimer();
    EXPECT_TRUE(refreshManager->hasPendingRefresh());
    
    // Wait for second expiration
    processEvents(120);
    EXPECT_EQ(signalEmitCount, 2);
}

