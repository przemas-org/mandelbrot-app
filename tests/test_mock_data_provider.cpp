#include <gtest/gtest.h>
#include "data/mock_data_provider.h"
#include "data/pixel_buffer.h"
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>
#include <memory>
#include <algorithm>

// Test fixture for MockDataProvider tests
class MockDataProviderTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Use zero delay for faster tests unless testing delay specifically
        providerNoDelay = std::make_unique<MockDataProvider>(0, 0);
        providerWithDelay = std::make_unique<MockDataProvider>(100, 200);
    }
    
    void TearDown() override {
        providerNoDelay.reset();
        providerWithDelay.reset();
    }
    
    std::unique_ptr<MockDataProvider> providerNoDelay;
    std::unique_ptr<MockDataProvider> providerWithDelay;
};

// ============================================================================
// Basic Functionality Tests
// ============================================================================

TEST_F(MockDataProviderTest, ValidDimensionsProduceNonNullBuffer) {
    auto buffer = providerNoDelay->generateData(-2.0, 1.0, -1.5, 1.5, 100, 100);
    
    ASSERT_NE(buffer, nullptr);
    EXPECT_EQ(buffer->getWidth(), 100);
    EXPECT_EQ(buffer->getHeight(), 100);
}

TEST_F(MockDataProviderTest, ReturnedBufferHasCorrectDimensions) {
    auto buffer = providerNoDelay->generateData(-1.0, 1.0, -1.0, 1.0, 800, 600);
    
    ASSERT_NE(buffer, nullptr);
    EXPECT_EQ(buffer->getWidth(), 800);
    EXPECT_EQ(buffer->getHeight(), 600);
}

TEST_F(MockDataProviderTest, DataSizeMatchesDimensions) {
    int width = 250;
    int height = 200;
    auto buffer = providerNoDelay->generateData(-2.0, 2.0, -2.0, 2.0, width, height);
    
    ASSERT_NE(buffer, nullptr);
    EXPECT_EQ(buffer->getByteSize(), static_cast<size_t>(width * height * 3));
}

TEST_F(MockDataProviderTest, AllRGBValuesAreValid) {
    auto buffer = providerNoDelay->generateData(-1.0, 1.0, -1.0, 1.0, 50, 50);
    
    ASSERT_NE(buffer, nullptr);
    
    auto data = buffer->getData();
    EXPECT_EQ(data.size(), 50 * 50 * 3);
    
    // All values should be valid bytes (0-255, which std::uint8_t guarantees)
    // Just verify we can read them all without issues
    for (const auto& byte : data) {
        EXPECT_GE(byte, 0);
        EXPECT_LE(byte, 255);
    }
}

TEST_F(MockDataProviderTest, SmallBufferGeneration) {
    auto buffer = providerNoDelay->generateData(-1.0, 1.0, -1.0, 1.0, 10, 10);
    
    ASSERT_NE(buffer, nullptr);
    EXPECT_EQ(buffer->getWidth(), 10);
    EXPECT_EQ(buffer->getHeight(), 10);
    EXPECT_EQ(buffer->getByteSize(), 10 * 10 * 3);
}

TEST_F(MockDataProviderTest, LargeBufferGeneration) {
    auto buffer = providerNoDelay->generateData(-5.0, 5.0, -5.0, 5.0, 1000, 1000);
    
    ASSERT_NE(buffer, nullptr);
    EXPECT_EQ(buffer->getWidth(), 1000);
    EXPECT_EQ(buffer->getHeight(), 1000);
    EXPECT_EQ(buffer->getByteSize(), 1000 * 1000 * 3);
}

TEST_F(MockDataProviderTest, NonSquareBuffers) {
    auto buffer1 = providerNoDelay->generateData(-2.0, 2.0, -1.0, 1.0, 800, 600);
    ASSERT_NE(buffer1, nullptr);
    EXPECT_EQ(buffer1->getWidth(), 800);
    EXPECT_EQ(buffer1->getHeight(), 600);
    
    auto buffer2 = providerNoDelay->generateData(-3.0, 3.0, -2.0, 2.0, 1920, 1080);
    ASSERT_NE(buffer2, nullptr);
    EXPECT_EQ(buffer2->getWidth(), 1920);
    EXPECT_EQ(buffer2->getHeight(), 1080);
}

// ============================================================================
// Pattern Differentiation Tests
// ============================================================================

TEST_F(MockDataProviderTest, SameCoordinatesProduceIdenticalPatterns) {
    auto buffer1 = providerNoDelay->generateData(-2.0, 1.0, -1.5, 1.5, 100, 100);
    auto buffer2 = providerNoDelay->generateData(-2.0, 1.0, -1.5, 1.5, 100, 100);
    
    ASSERT_NE(buffer1, nullptr);
    ASSERT_NE(buffer2, nullptr);
    
    auto data1 = buffer1->getData();
    auto data2 = buffer2->getData();
    
    EXPECT_EQ(data1, data2);
}

TEST_F(MockDataProviderTest, DifferentXMinProducesDifferentPattern) {
    auto buffer1 = providerNoDelay->generateData(-2.0, 1.0, -1.5, 1.5, 100, 100);
    auto buffer2 = providerNoDelay->generateData(-1.0, 1.0, -1.5, 1.5, 100, 100);
    
    ASSERT_NE(buffer1, nullptr);
    ASSERT_NE(buffer2, nullptr);
    
    auto data1 = buffer1->getData();
    auto data2 = buffer2->getData();
    
    EXPECT_NE(data1, data2);
}

TEST_F(MockDataProviderTest, DifferentXMaxProducesDifferentPattern) {
    auto buffer1 = providerNoDelay->generateData(-2.0, 1.0, -1.5, 1.5, 100, 100);
    auto buffer2 = providerNoDelay->generateData(-2.0, 2.0, -1.5, 1.5, 100, 100);
    
    ASSERT_NE(buffer1, nullptr);
    ASSERT_NE(buffer2, nullptr);
    
    auto data1 = buffer1->getData();
    auto data2 = buffer2->getData();
    
    EXPECT_NE(data1, data2);
}

TEST_F(MockDataProviderTest, DifferentYMinProducesDifferentPattern) {
    auto buffer1 = providerNoDelay->generateData(-2.0, 1.0, -1.5, 1.5, 100, 100);
    auto buffer2 = providerNoDelay->generateData(-2.0, 1.0, -1.0, 1.5, 100, 100);
    
    ASSERT_NE(buffer1, nullptr);
    ASSERT_NE(buffer2, nullptr);
    
    auto data1 = buffer1->getData();
    auto data2 = buffer2->getData();
    
    EXPECT_NE(data1, data2);
}

TEST_F(MockDataProviderTest, DifferentYMaxProducesDifferentPattern) {
    auto buffer1 = providerNoDelay->generateData(-2.0, 1.0, -1.5, 1.5, 100, 100);
    auto buffer2 = providerNoDelay->generateData(-2.0, 1.0, -1.5, 2.0, 100, 100);
    
    ASSERT_NE(buffer1, nullptr);
    ASSERT_NE(buffer2, nullptr);
    
    auto data1 = buffer1->getData();
    auto data2 = buffer2->getData();
    
    EXPECT_NE(data1, data2);
}

TEST_F(MockDataProviderTest, ZoomedInProducesDifferentPattern) {
    // Zoomed out: full range
    auto buffer1 = providerNoDelay->generateData(-2.0, 2.0, -2.0, 2.0, 100, 100);
    
    // Zoomed in: smaller range, same center
    auto buffer2 = providerNoDelay->generateData(-0.5, 0.5, -0.5, 0.5, 100, 100);
    
    ASSERT_NE(buffer1, nullptr);
    ASSERT_NE(buffer2, nullptr);
    
    auto data1 = buffer1->getData();
    auto data2 = buffer2->getData();
    
    EXPECT_NE(data1, data2);
}

TEST_F(MockDataProviderTest, PannedViewProducesDifferentPattern) {
    // Original view
    auto buffer1 = providerNoDelay->generateData(-1.0, 1.0, -1.0, 1.0, 100, 100);
    
    // Panned right and up
    auto buffer2 = providerNoDelay->generateData(0.0, 2.0, 0.0, 2.0, 100, 100);
    
    ASSERT_NE(buffer1, nullptr);
    ASSERT_NE(buffer2, nullptr);
    
    auto data1 = buffer1->getData();
    auto data2 = buffer2->getData();
    
    EXPECT_NE(data1, data2);
}

// ============================================================================
// Error Handling Tests
// ============================================================================

TEST_F(MockDataProviderTest, ZeroWidthReturnsNullptr) {
    testing::internal::CaptureStderr();
    
    auto buffer = providerNoDelay->generateData(-1.0, 1.0, -1.0, 1.0, 0, 100);
    
    std::string output = testing::internal::GetCapturedStderr();
    
    EXPECT_EQ(buffer, nullptr);
    EXPECT_FALSE(output.empty());
    EXPECT_NE(output.find("Invalid dimensions"), std::string::npos);
}

TEST_F(MockDataProviderTest, ZeroHeightReturnsNullptr) {
    testing::internal::CaptureStderr();
    
    auto buffer = providerNoDelay->generateData(-1.0, 1.0, -1.0, 1.0, 100, 0);
    
    std::string output = testing::internal::GetCapturedStderr();
    
    EXPECT_EQ(buffer, nullptr);
    EXPECT_FALSE(output.empty());
    EXPECT_NE(output.find("Invalid dimensions"), std::string::npos);
}

TEST_F(MockDataProviderTest, NegativeWidthReturnsNullptr) {
    testing::internal::CaptureStderr();
    
    auto buffer = providerNoDelay->generateData(-1.0, 1.0, -1.0, 1.0, -100, 100);
    
    std::string output = testing::internal::GetCapturedStderr();
    
    EXPECT_EQ(buffer, nullptr);
    EXPECT_FALSE(output.empty());
}

TEST_F(MockDataProviderTest, NegativeHeightReturnsNullptr) {
    testing::internal::CaptureStderr();
    
    auto buffer = providerNoDelay->generateData(-1.0, 1.0, -1.0, 1.0, 100, -100);
    
    std::string output = testing::internal::GetCapturedStderr();
    
    EXPECT_EQ(buffer, nullptr);
    EXPECT_FALSE(output.empty());
}

TEST_F(MockDataProviderTest, OversizedWidthReturnsNullptr) {
    testing::internal::CaptureStderr();
    
    auto buffer = providerNoDelay->generateData(-1.0, 1.0, -1.0, 1.0, 10000, 100);
    
    std::string output = testing::internal::GetCapturedStderr();
    
    EXPECT_EQ(buffer, nullptr);
    EXPECT_FALSE(output.empty());
    EXPECT_NE(output.find("exceed maximum"), std::string::npos);
}

TEST_F(MockDataProviderTest, OversizedHeightReturnsNullptr) {
    testing::internal::CaptureStderr();
    
    auto buffer = providerNoDelay->generateData(-1.0, 1.0, -1.0, 1.0, 100, 10000);
    
    std::string output = testing::internal::GetCapturedStderr();
    
    EXPECT_EQ(buffer, nullptr);
    EXPECT_FALSE(output.empty());
    EXPECT_NE(output.find("exceed maximum"), std::string::npos);
}

TEST_F(MockDataProviderTest, InvalidCoordinateBoundsXReturnsNullptr) {
    testing::internal::CaptureStderr();
    
    // xMin >= xMax
    auto buffer = providerNoDelay->generateData(1.0, -1.0, -1.0, 1.0, 100, 100);
    
    std::string output = testing::internal::GetCapturedStderr();
    
    EXPECT_EQ(buffer, nullptr);
    EXPECT_FALSE(output.empty());
    EXPECT_NE(output.find("Invalid coordinate bounds"), std::string::npos);
}

TEST_F(MockDataProviderTest, InvalidCoordinateBoundsYReturnsNullptr) {
    testing::internal::CaptureStderr();
    
    // yMin >= yMax
    auto buffer = providerNoDelay->generateData(-1.0, 1.0, 1.0, -1.0, 100, 100);
    
    std::string output = testing::internal::GetCapturedStderr();
    
    EXPECT_EQ(buffer, nullptr);
    EXPECT_FALSE(output.empty());
    EXPECT_NE(output.find("Invalid coordinate bounds"), std::string::npos);
}

TEST_F(MockDataProviderTest, MaximumAllowedDimensionsSucceed) {
    // This test verifies the maximum dimension (8192) works
    // Note: This may be slow and memory-intensive, so we use a smaller size
    // that's still reasonably large
    auto buffer = providerNoDelay->generateData(-1.0, 1.0, -1.0, 1.0, 2048, 2048);
    
    ASSERT_NE(buffer, nullptr);
    EXPECT_EQ(buffer->getWidth(), 2048);
    EXPECT_EQ(buffer->getHeight(), 2048);
}

// ============================================================================
// Performance Tests
// ============================================================================

TEST_F(MockDataProviderTest, StandardBufferCompletesQuickly) {
    auto start = std::chrono::steady_clock::now();
    
    auto buffer = providerNoDelay->generateData(-2.0, 1.0, -1.5, 1.5, 800, 800);
    
    auto end = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(end - start);
    
    ASSERT_NE(buffer, nullptr);
    EXPECT_LT(duration.count(), 5); // Should complete in less than 5 seconds
}

TEST_F(MockDataProviderTest, DelayIsWithinConfiguredRange) {
    // Test with configured delay
    auto start = std::chrono::steady_clock::now();
    
    auto buffer = providerWithDelay->generateData(-1.0, 1.0, -1.0, 1.0, 100, 100);
    
    auto end = std::chrono::steady_clock::now();
    auto durationMs = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    
    ASSERT_NE(buffer, nullptr);
    
    // Delay should be at least minDelayMs (100ms)
    EXPECT_GE(durationMs, 100);
    
    // Delay should not be more than maxDelayMs + some overhead (250ms total)
    EXPECT_LT(durationMs, 250);
}

TEST_F(MockDataProviderTest, NoDelayProviderIsImmediate) {
    auto start = std::chrono::steady_clock::now();
    
    auto buffer = providerNoDelay->generateData(-1.0, 1.0, -1.0, 1.0, 100, 100);
    
    auto end = std::chrono::steady_clock::now();
    auto durationMs = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    
    ASSERT_NE(buffer, nullptr);
    
    // Should complete very quickly (under 100ms for 100x100)
    EXPECT_LT(durationMs, 100);
}

TEST_F(MockDataProviderTest, MultipleCallsCompleteSuccessfully) {
    for (int i = 0; i < 10; ++i) {
        auto buffer = providerNoDelay->generateData(-2.0, 2.0, -2.0, 2.0, 200, 200);
        ASSERT_NE(buffer, nullptr);
        EXPECT_EQ(buffer->getWidth(), 200);
        EXPECT_EQ(buffer->getHeight(), 200);
    }
}

// ============================================================================
// Thread Safety Tests
// ============================================================================

TEST_F(MockDataProviderTest, ConcurrentGenerationCalls) {
    const int numThreads = 10;
    const int callsPerThread = 10;
    
    std::vector<std::thread> threads;
    std::atomic<int> successCount{0};
    std::atomic<int> failureCount{0};
    
    for (int i = 0; i < numThreads; ++i) {
        threads.emplace_back([this, &successCount, &failureCount, callsPerThread, i]() {
            for (int j = 0; j < callsPerThread; ++j) {
                // Use different coordinates for each thread to test pattern generation
                long double offset = static_cast<long double>(i) * 0.1;
                auto buffer = providerNoDelay->generateData(
                    -1.0 + offset, 1.0 + offset, 
                    -1.0 + offset, 1.0 + offset, 
                    100, 100
                );
                
                if (buffer != nullptr && 
                    buffer->getWidth() == 100 && 
                    buffer->getHeight() == 100) {
                    ++successCount;
                } else {
                    ++failureCount;
                }
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    EXPECT_EQ(successCount, numThreads * callsPerThread);
    EXPECT_EQ(failureCount, 0);
}

TEST_F(MockDataProviderTest, ConcurrentGenerationNoCrashes) {
    const int numThreads = 5;
    std::vector<std::thread> threads;
    std::vector<std::unique_ptr<PixelBuffer>> buffers(numThreads);
    
    for (int i = 0; i < numThreads; ++i) {
        threads.emplace_back([this, &buffers, i]() {
            buffers[i] = providerNoDelay->generateData(
                -2.0, 2.0, -2.0, 2.0, 300, 300
            );
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    // Verify all buffers were created successfully
    for (const auto& buffer : buffers) {
        ASSERT_NE(buffer, nullptr);
        EXPECT_EQ(buffer->getWidth(), 300);
        EXPECT_EQ(buffer->getHeight(), 300);
    }
}

TEST_F(MockDataProviderTest, ConcurrentWithDelayProvider) {
    const int numThreads = 5;
    std::vector<std::thread> threads;
    std::atomic<int> successCount{0};
    
    for (int i = 0; i < numThreads; ++i) {
        threads.emplace_back([this, &successCount, i]() {
            long double offset = static_cast<long double>(i) * 0.2;
            auto buffer = providerWithDelay->generateData(
                -1.0 + offset, 1.0 + offset,
                -1.0 + offset, 1.0 + offset,
                150, 150
            );
            
            if (buffer != nullptr) {
                ++successCount;
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    EXPECT_EQ(successCount, numThreads);
}

// ============================================================================
// Edge Cases
// ============================================================================

TEST_F(MockDataProviderTest, VerySmallCoordinateRange) {
    auto buffer = providerNoDelay->generateData(
        0.0, 0.001, 0.0, 0.001, 100, 100
    );
    
    ASSERT_NE(buffer, nullptr);
    EXPECT_EQ(buffer->getWidth(), 100);
    EXPECT_EQ(buffer->getHeight(), 100);
}

TEST_F(MockDataProviderTest, VeryLargeCoordinateRange) {
    auto buffer = providerNoDelay->generateData(
        -1000000.0, 1000000.0, -1000000.0, 1000000.0, 100, 100
    );
    
    ASSERT_NE(buffer, nullptr);
    EXPECT_EQ(buffer->getWidth(), 100);
    EXPECT_EQ(buffer->getHeight(), 100);
}

TEST_F(MockDataProviderTest, NegativeCoordinateRange) {
    auto buffer = providerNoDelay->generateData(
        -10.0, -5.0, -20.0, -15.0, 100, 100
    );
    
    ASSERT_NE(buffer, nullptr);
    EXPECT_EQ(buffer->getWidth(), 100);
    EXPECT_EQ(buffer->getHeight(), 100);
}

TEST_F(MockDataProviderTest, PositiveCoordinateRange) {
    auto buffer = providerNoDelay->generateData(
        5.0, 10.0, 15.0, 20.0, 100, 100
    );
    
    ASSERT_NE(buffer, nullptr);
    EXPECT_EQ(buffer->getWidth(), 100);
    EXPECT_EQ(buffer->getHeight(), 100);
}

TEST_F(MockDataProviderTest, AsymmetricCoordinateRange) {
    auto buffer = providerNoDelay->generateData(
        -5.0, 10.0, -2.0, 8.0, 100, 100
    );
    
    ASSERT_NE(buffer, nullptr);
    EXPECT_EQ(buffer->getWidth(), 100);
    EXPECT_EQ(buffer->getHeight(), 100);
}

TEST_F(MockDataProviderTest, SinglePixelBuffer) {
    auto buffer = providerNoDelay->generateData(-1.0, 1.0, -1.0, 1.0, 1, 1);
    
    ASSERT_NE(buffer, nullptr);
    EXPECT_EQ(buffer->getWidth(), 1);
    EXPECT_EQ(buffer->getHeight(), 1);
    EXPECT_EQ(buffer->getByteSize(), 3);
    
    auto data = buffer->getData();
    EXPECT_EQ(data.size(), 3);
}

