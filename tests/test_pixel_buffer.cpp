#include <gtest/gtest.h>
#include "data/pixel_buffer.h"
#include <thread>
#include <vector>
#include <algorithm>
#include <random>

// Test fixture for PixelBuffer tests
class PixelBufferTest : public ::testing::Test {
protected:
    QString errorMessage;

    void SetUp() override {
        errorMessage.clear();
    }
};

// ============================================================================
// Basic Functionality Tests
// ============================================================================

TEST_F(PixelBufferTest, DefaultConstructorCreatesEmptyBuffer) {
    PixelBuffer buffer;
    
    EXPECT_EQ(buffer.getWidth(), 0);
    EXPECT_EQ(buffer.getHeight(), 0);
    EXPECT_EQ(buffer.getByteSize(), 0);
    EXPECT_TRUE(buffer.getData().empty());
    EXPECT_TRUE(buffer.validate(errorMessage));
    EXPECT_TRUE(errorMessage.isEmpty());
}

TEST_F(PixelBufferTest, DimensionConstructorAllocatesCorrectSize) {
    PixelBuffer buffer(800, 600);
    
    EXPECT_EQ(buffer.getWidth(), 800);
    EXPECT_EQ(buffer.getHeight(), 600);
    EXPECT_EQ(buffer.getByteSize(), 800 * 600 * 3);
    
    auto data = buffer.getData();
    EXPECT_EQ(data.size(), 800 * 600 * 3);
    
    // Check data is zero-initialized
    EXPECT_TRUE(std::all_of(data.begin(), data.end(), [](std::uint8_t val) { return val == 0; }));
}

TEST_F(PixelBufferTest, DataConstructorStoresCorrectData) {
    std::vector<std::uint8_t> testData(10 * 10 * 3);
    for (size_t i = 0; i < testData.size(); ++i) {
        testData[i] = static_cast<std::uint8_t>(i % 256);
    }
    
    PixelBuffer buffer(10, 10, testData);
    
    EXPECT_EQ(buffer.getWidth(), 10);
    EXPECT_EQ(buffer.getHeight(), 10);
    EXPECT_EQ(buffer.getByteSize(), 10 * 10 * 3);
    
    auto retrievedData = buffer.getData();
    EXPECT_EQ(retrievedData, testData);
}

TEST_F(PixelBufferTest, DataConstructorWithMoveStoresCorrectData) {
    std::vector<std::uint8_t> testData(10 * 10 * 3);
    for (size_t i = 0; i < testData.size(); ++i) {
        testData[i] = static_cast<std::uint8_t>(i % 256);
    }
    
    auto testDataCopy = testData;
    PixelBuffer buffer(10, 10, std::move(testData));
    
    EXPECT_EQ(buffer.getWidth(), 10);
    EXPECT_EQ(buffer.getHeight(), 10);
    
    auto retrievedData = buffer.getData();
    EXPECT_EQ(retrievedData, testDataCopy);
}

TEST_F(PixelBufferTest, GettersReturnCorrectValues) {
    std::vector<std::uint8_t> testData(5 * 5 * 3, 42);
    PixelBuffer buffer(5, 5, testData);
    
    EXPECT_EQ(buffer.getWidth(), 5);
    EXPECT_EQ(buffer.getHeight(), 5);
    EXPECT_EQ(buffer.getByteSize(), 5 * 5 * 3);
    
    auto data = buffer.getData();
    EXPECT_EQ(data.size(), 5 * 5 * 3);
    EXPECT_TRUE(std::all_of(data.begin(), data.end(), [](std::uint8_t val) { return val == 42; }));
    
    // Timestamp should be recent
    auto timestamp = buffer.getTimestamp();
    EXPECT_TRUE(timestamp.isValid());
}

// ============================================================================
// Size Validation Tests
// ============================================================================

TEST_F(PixelBufferTest, RejectZeroWidth) {
    EXPECT_THROW({
        PixelBuffer buffer(0, 10);
    }, std::invalid_argument);
}

TEST_F(PixelBufferTest, RejectZeroHeight) {
    EXPECT_THROW({
        PixelBuffer buffer(10, 0);
    }, std::invalid_argument);
}

TEST_F(PixelBufferTest, AcceptZeroDimensions) {
    // 0×0 is valid (empty buffer)
    EXPECT_NO_THROW({
        PixelBuffer buffer(0, 0);
    });
}

TEST_F(PixelBufferTest, RejectNegativeWidth) {
    EXPECT_THROW({
        PixelBuffer buffer(-10, 10);
    }, std::invalid_argument);
}

TEST_F(PixelBufferTest, RejectNegativeHeight) {
    EXPECT_THROW({
        PixelBuffer buffer(10, -10);
    }, std::invalid_argument);
}

TEST_F(PixelBufferTest, RejectMismatchedDataSizeTooSmall) {
    std::vector<std::uint8_t> smallData(10 * 10 * 3 - 1); // One byte too small
    
    EXPECT_THROW({
        PixelBuffer buffer(10, 10, smallData);
    }, std::invalid_argument);
}

TEST_F(PixelBufferTest, RejectMismatchedDataSizeTooLarge) {
    std::vector<std::uint8_t> largeData(10 * 10 * 3 + 1); // One byte too large
    
    EXPECT_THROW({
        PixelBuffer buffer(10, 10, largeData);
    }, std::invalid_argument);
}

TEST_F(PixelBufferTest, AcceptMaximumDimensions) {
    // This should succeed
    EXPECT_NO_THROW({
        PixelBuffer buffer(8192, 8192);
    });
}

TEST_F(PixelBufferTest, RejectOversizedWidth) {
    EXPECT_THROW({
        PixelBuffer buffer(8193, 100);
    }, std::invalid_argument);
}

TEST_F(PixelBufferTest, RejectOversizedHeight) {
    EXPECT_THROW({
        PixelBuffer buffer(100, 8193);
    }, std::invalid_argument);
}

// ============================================================================
// setData Tests
// ============================================================================

TEST_F(PixelBufferTest, SetDataUpdatesBuffer) {
    PixelBuffer buffer(10, 10);
    
    std::vector<std::uint8_t> newData(20 * 20 * 3, 123);
    EXPECT_TRUE(buffer.setData(20, 20, newData, errorMessage));
    EXPECT_TRUE(errorMessage.isEmpty());
    
    EXPECT_EQ(buffer.getWidth(), 20);
    EXPECT_EQ(buffer.getHeight(), 20);
    
    auto data = buffer.getData();
    EXPECT_EQ(data.size(), 20 * 20 * 3);
    EXPECT_TRUE(std::all_of(data.begin(), data.end(), [](std::uint8_t val) { return val == 123; }));
}

TEST_F(PixelBufferTest, SetDataWithMoveUpdatesBuffer) {
    PixelBuffer buffer(10, 10);
    
    std::vector<std::uint8_t> newData(20 * 20 * 3, 99);
    EXPECT_TRUE(buffer.setData(20, 20, std::move(newData), errorMessage));
    EXPECT_TRUE(errorMessage.isEmpty());
    
    EXPECT_EQ(buffer.getWidth(), 20);
    EXPECT_EQ(buffer.getHeight(), 20);
}

TEST_F(PixelBufferTest, SetDataRejectsInvalidDimensions) {
    PixelBuffer buffer(10, 10);
    
    std::vector<std::uint8_t> data(10 * 10 * 3);
    EXPECT_FALSE(buffer.setData(-1, 10, data, errorMessage));
    EXPECT_FALSE(errorMessage.isEmpty());
}

TEST_F(PixelBufferTest, SetDataRejectsMismatchedSize) {
    PixelBuffer buffer(10, 10);
    
    std::vector<std::uint8_t> wrongData(20 * 20 * 3); // Wrong size for 10×10
    EXPECT_FALSE(buffer.setData(10, 10, wrongData, errorMessage));
    EXPECT_FALSE(errorMessage.isEmpty());
    EXPECT_TRUE(errorMessage.contains("mismatch"));
}

TEST_F(PixelBufferTest, SetDataUpdatesTimestamp) {
    PixelBuffer buffer(10, 10);
    auto initialTimestamp = buffer.getTimestamp();
    
    // Sleep briefly to ensure timestamp difference
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    
    std::vector<std::uint8_t> newData(10 * 10 * 3, 1);
    buffer.setData(10, 10, newData, errorMessage);
    
    auto newTimestamp = buffer.getTimestamp();
    EXPECT_GT(newTimestamp, initialTimestamp);
}

// ============================================================================
// Memory Management Tests
// ============================================================================

TEST_F(PixelBufferTest, LargeBufferAllocation) {
    // 4096×4096 = ~48MB
    EXPECT_NO_THROW({
        PixelBuffer buffer(4096, 4096);
        EXPECT_EQ(buffer.getWidth(), 4096);
        EXPECT_EQ(buffer.getHeight(), 4096);
        EXPECT_EQ(buffer.getByteSize(), 4096 * 4096 * 3);
    });
}

TEST_F(PixelBufferTest, MaximumBufferAllocation) {
    // 8192×8192 = ~192MB
    EXPECT_NO_THROW({
        PixelBuffer buffer(8192, 8192);
        EXPECT_EQ(buffer.getWidth(), 8192);
        EXPECT_EQ(buffer.getHeight(), 8192);
        EXPECT_EQ(buffer.getByteSize(), 8192 * 8192 * 3);
    });
}

TEST_F(PixelBufferTest, SinglePixelBuffer) {
    PixelBuffer buffer(1, 1);
    
    EXPECT_EQ(buffer.getWidth(), 1);
    EXPECT_EQ(buffer.getHeight(), 1);
    EXPECT_EQ(buffer.getByteSize(), 3);
    
    auto data = buffer.getData();
    EXPECT_EQ(data.size(), 3);
}

// ============================================================================
// Copy/Move Semantics Tests
// ============================================================================

TEST_F(PixelBufferTest, CopyConstructorCopiesData) {
    std::vector<std::uint8_t> testData(10 * 10 * 3, 77);
    PixelBuffer original(10, 10, testData);
    
    PixelBuffer copy(original);
    
    EXPECT_EQ(copy.getWidth(), original.getWidth());
    EXPECT_EQ(copy.getHeight(), original.getHeight());
    EXPECT_EQ(copy.getData(), original.getData());
}

TEST_F(PixelBufferTest, CopyAssignmentCopiesData) {
    std::vector<std::uint8_t> testData(10 * 10 * 3, 88);
    PixelBuffer original(10, 10, testData);
    
    PixelBuffer copy;
    copy = original;
    
    EXPECT_EQ(copy.getWidth(), original.getWidth());
    EXPECT_EQ(copy.getHeight(), original.getHeight());
    EXPECT_EQ(copy.getData(), original.getData());
}

TEST_F(PixelBufferTest, MoveConstructorTransfersData) {
    std::vector<std::uint8_t> testData(10 * 10 * 3, 99);
    PixelBuffer original(10, 10, testData);
    
    PixelBuffer moved(std::move(original));
    
    EXPECT_EQ(moved.getWidth(), 10);
    EXPECT_EQ(moved.getHeight(), 10);
    EXPECT_EQ(moved.getByteSize(), 10 * 10 * 3);
    
    // Original should be empty after move
    EXPECT_EQ(original.getWidth(), 0);
    EXPECT_EQ(original.getHeight(), 0);
}

TEST_F(PixelBufferTest, MoveAssignmentTransfersData) {
    std::vector<std::uint8_t> testData(10 * 10 * 3, 111);
    PixelBuffer original(10, 10, testData);
    
    PixelBuffer moved;
    moved = std::move(original);
    
    EXPECT_EQ(moved.getWidth(), 10);
    EXPECT_EQ(moved.getHeight(), 10);
    EXPECT_EQ(moved.getByteSize(), 10 * 10 * 3);
    
    // Original should be empty after move
    EXPECT_EQ(original.getWidth(), 0);
    EXPECT_EQ(original.getHeight(), 0);
}

TEST_F(PixelBufferTest, SelfAssignmentHandled) {
    std::vector<std::uint8_t> testData(10 * 10 * 3, 55);
    PixelBuffer buffer(10, 10, testData);
    
    buffer = buffer; // Self-assignment
    
    EXPECT_EQ(buffer.getWidth(), 10);
    EXPECT_EQ(buffer.getHeight(), 10);
    EXPECT_EQ(buffer.getData(), testData);
}

// ============================================================================
// Thread Safety Tests
// ============================================================================

TEST_F(PixelBufferTest, ConcurrentReads) {
    std::vector<std::uint8_t> testData(100 * 100 * 3, 42);
    PixelBuffer buffer(100, 100, testData);
    
    const int numThreads = 10;
    const int readsPerThread = 1000;
    std::vector<std::thread> threads;
    std::atomic<int> successCount{0};
    
    for (int i = 0; i < numThreads; ++i) {
        threads.emplace_back([&buffer, &successCount, readsPerThread]() {
            for (int j = 0; j < readsPerThread; ++j) {
                auto data = buffer.getData();
                int width = buffer.getWidth();
                int height = buffer.getHeight();
                
                if (width == 100 && height == 100 && data.size() == 100 * 100 * 3) {
                    ++successCount;
                }
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    EXPECT_EQ(successCount, numThreads * readsPerThread);
}

TEST_F(PixelBufferTest, ConcurrentWrites) {
    PixelBuffer buffer(10, 10);
    
    const int numThreads = 10;
    const int writesPerThread = 100;
    std::vector<std::thread> threads;
    std::atomic<int> successCount{0};
    
    for (int i = 0; i < numThreads; ++i) {
        threads.emplace_back([&buffer, &successCount, writesPerThread, i]() {
            for (int j = 0; j < writesPerThread; ++j) {
                std::vector<std::uint8_t> data(10 * 10 * 3, static_cast<std::uint8_t>(i));
                QString error;
                if (buffer.setData(10, 10, std::move(data), error)) {
                    ++successCount;
                }
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    EXPECT_EQ(successCount, numThreads * writesPerThread);
}

TEST_F(PixelBufferTest, MixedReadWriteOperations) {
    std::vector<std::uint8_t> initialData(50 * 50 * 3, 1);
    PixelBuffer buffer(50, 50, initialData);
    
    const int numReaders = 5;
    const int numWriters = 2;
    const int operationsPerThread = 500;
    
    std::vector<std::thread> threads;
    std::atomic<int> readSuccesses{0};
    std::atomic<int> writeSuccesses{0};
    
    // Reader threads
    for (int i = 0; i < numReaders; ++i) {
        threads.emplace_back([&buffer, &readSuccesses, operationsPerThread]() {
            for (int j = 0; j < operationsPerThread; ++j) {
                auto data = buffer.getData();
                int width = buffer.getWidth();
                int height = buffer.getHeight();
                
                // Verify consistency
                if (width > 0 && height > 0 && data.size() == static_cast<size_t>(width * height * 3)) {
                    ++readSuccesses;
                }
            }
        });
    }
    
    // Writer threads
    for (int i = 0; i < numWriters; ++i) {
        threads.emplace_back([&buffer, &writeSuccesses, operationsPerThread, i]() {
            for (int j = 0; j < operationsPerThread; ++j) {
                std::vector<std::uint8_t> data(50 * 50 * 3, static_cast<std::uint8_t>(i + 10));
                QString error;
                if (buffer.setData(50, 50, std::move(data), error)) {
                    ++writeSuccesses;
                }
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    EXPECT_EQ(readSuccesses, numReaders * operationsPerThread);
    EXPECT_EQ(writeSuccesses, numWriters * operationsPerThread);
}

TEST_F(PixelBufferTest, ConcurrentCopyOperations) {
    std::vector<std::uint8_t> testData(100 * 100 * 3, 77);
    PixelBuffer original(100, 100, testData);
    
    const int numThreads = 10;
    std::vector<std::thread> threads;
    std::vector<std::unique_ptr<PixelBuffer>> copies(numThreads);
    
    for (int i = 0; i < numThreads; ++i) {
        threads.emplace_back([&original, &copies, i]() {
            copies[i] = std::make_unique<PixelBuffer>(original);
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    // Verify all copies are correct
    for (const auto& copy : copies) {
        EXPECT_EQ(copy->getWidth(), 100);
        EXPECT_EQ(copy->getHeight(), 100);
        EXPECT_EQ(copy->getByteSize(), 100 * 100 * 3);
    }
}

// ============================================================================
// Edge Cases
// ============================================================================

TEST_F(PixelBufferTest, NonSquareBuffers) {
    PixelBuffer buffer1(800, 600);
    EXPECT_EQ(buffer1.getWidth(), 800);
    EXPECT_EQ(buffer1.getHeight(), 600);
    EXPECT_EQ(buffer1.getByteSize(), 800 * 600 * 3);
    
    PixelBuffer buffer2(1920, 1080);
    EXPECT_EQ(buffer2.getWidth(), 1920);
    EXPECT_EQ(buffer2.getHeight(), 1080);
    EXPECT_EQ(buffer2.getByteSize(), 1920 * 1080 * 3);
}

TEST_F(PixelBufferTest, ValidateConsistency) {
    PixelBuffer buffer(10, 10);
    
    EXPECT_TRUE(buffer.validate(errorMessage));
    EXPECT_TRUE(errorMessage.isEmpty());
}

TEST_F(PixelBufferTest, EmptyBufferIsValid) {
    PixelBuffer buffer;
    
    EXPECT_TRUE(buffer.validate(errorMessage));
    EXPECT_TRUE(errorMessage.isEmpty());
}

// ============================================================================
// Error Message Tests
// ============================================================================

TEST_F(PixelBufferTest, ErrorMessageForNegativeDimension) {
    std::vector<std::uint8_t> data(10 * 10 * 3);
    PixelBuffer buffer;
    
    EXPECT_FALSE(buffer.setData(-5, 10, data, errorMessage));
    EXPECT_TRUE(errorMessage.contains("negative") || errorMessage.contains("non-negative"));
}

TEST_F(PixelBufferTest, ErrorMessageForOversizedDimension) {
    std::vector<std::uint8_t> data;
    PixelBuffer buffer;
    
    EXPECT_FALSE(buffer.setData(10000, 10, data, errorMessage));
    EXPECT_TRUE(errorMessage.contains("maximum") || errorMessage.contains("exceeds"));
}

TEST_F(PixelBufferTest, ErrorMessageForDataMismatch) {
    std::vector<std::uint8_t> wrongData(100); // Wrong size
    PixelBuffer buffer;
    
    EXPECT_FALSE(buffer.setData(10, 10, wrongData, errorMessage));
    EXPECT_TRUE(errorMessage.contains("mismatch") || errorMessage.contains("expected"));
}

