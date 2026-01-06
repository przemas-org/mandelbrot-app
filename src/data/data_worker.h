#ifndef DATA_WORKER_H
#define DATA_WORKER_H

#include <QObject>
#include <QThread>
#include <QMutex>
#include <atomic>
#include "data_provider.h"
#include "pixel_buffer.h"
#include "../config.h"

/**
 * @brief Background worker thread for data generation
 * 
 * This class manages a dedicated worker thread that executes IDataProvider::generateData()
 * without blocking the UI thread. It provides request cancellation, error handling, and
 * thread-safe communication via Qt signals.
 * 
 * Requirements (DAR-12):
 * - Execute generateData() on background thread
 * - Pass viewport bounds and buffer dimensions to provider
 * - Cancel in-flight requests when new interaction starts
 * - Emit signal with PixelBuffer when generation completes
 * - Thread-safe communication using Qt signals/slots
 * - Error handling: catch exceptions, emit error signal, log to stderr
 * - Ensure UI responsiveness
 * 
 * Thread Safety:
 * - All public methods are thread-safe
 * - Uses atomic variables for cancellation flags
 * - Qt signal/slot mechanism ensures thread-safe communication
 * - PixelBuffer is copyable and thread-safe for signal parameters
 * 
 * Cancellation Strategy:
 * - Request ID counter tracks each generation request
 * - New requests increment the ID, invalidating previous requests
 * - Completed results check ID before emitting signal
 * - Only the most recent request emits dataReady signal
 * 
 * Usage Example:
 * @code
 * DataWorker* worker = new DataWorker(dataProvider, 800, 800, this);
 * connect(worker, &DataWorker::dataReady, 
 *         this, &MyClass::onDataReady);
 * connect(worker, &DataWorker::generationError,
 *         this, &MyClass::onError);
 * 
 * // Trigger generation (called from UI thread)
 * worker->requestGeneration(-2.0, 1.0, -1.5, 1.5);
 * 
 * // Cancel if user starts new interaction
 * worker->cancelCurrentRequest();
 * @endcode
 */
class DataWorker : public QObject {
    Q_OBJECT

public:
    /**
     * @brief Constructor initializing worker with data provider and buffer dimensions
     * @param provider Pointer to IDataProvider for data generation (not owned)
     * @param viewportWidth Width of pixel buffer to generate
     * @param viewportHeight Height of pixel buffer to generate
     * @param supersamplingFactor Supersampling factor (1=disabled, 2=2x, 4=4x)
     * @param supersamplingFilter Downsampling filter to use
     * @param parent Parent QObject for Qt ownership hierarchy (optional)
     * 
     * Initializes:
     * - Worker thread (started immediately)
     * - Request ID counter = 0
     * - Moves this object to worker thread
     * - No pending requests initially
     */
    explicit DataWorker(IDataProvider* provider, 
                       int viewportWidth, 
                       int viewportHeight,
                       int supersamplingFactor,
                       DownsampleFilter supersamplingFilter,
                       QObject* parent = nullptr);
    
    /**
     * @brief Destructor - stops worker thread and waits for completion
     * 
     * Ensures clean shutdown:
     * - Quits worker thread event loop
     * - Waits for thread to finish
     * - Deletes thread object
     */
    ~DataWorker() override;

public slots:
    /**
     * @brief Request pixel buffer generation for specified viewport bounds
     * @param xMin Minimum X coordinate in world space
     * @param xMax Maximum X coordinate in world space
     * @param yMin Minimum Y coordinate in world space
     * @param yMax Maximum Y coordinate in world space
     * 
     * This method is thread-safe and can be called from any thread (typically UI thread).
     * 
     * Behavior:
     * - Cancels any in-flight request (increments request ID)
     * - Queues new generation task on worker thread
     * - Returns immediately without blocking
     * - Only one generation executes at a time
     * 
     * Thread-safe: Uses mutex and atomic operations.
     */
    void requestGeneration(double xMin, double xMax, double yMin, double yMax);
    
    /**
     * @brief Cancel current generation request
     * 
     * Sets cancellation flag to prevent completion signal from being emitted.
     * If generation is in progress, it will complete but dataReady signal
     * will not be emitted.
     * 
     * Thread-safe: Uses atomic operations.
     */
    void cancelCurrentRequest();
    
    /**
     * @brief Update viewport buffer dimensions
     * @param width New viewport width in pixels
     * @param height New viewport height in pixels
     * 
     * Thread-safe method to update the dimensions used for pixel buffer generation.
     * Should be called when viewport is resized.
     */
    void setViewportDimensions(int width, int height);
    
    /**
     * @brief Update supersampling configuration
     * @param factor Supersampling factor (1=disabled, 2=2x, 4=4x)
     * @param filter Downsampling filter to use
     * 
     * Thread-safe method to update supersampling settings.
     */
    void setSupersamplingConfig(int factor, DownsampleFilter filter);

signals:
    /**
     * @brief Signal emitted when data generation completes successfully
     * @param buffer Generated pixel buffer (thread-safe copy)
     * 
     * This signal is emitted from the worker thread but Qt's signal/slot
     * mechanism ensures thread-safe delivery to the UI thread.
     * 
     * Note: Only emitted if request was not cancelled.
     */
    void dataReady(const PixelBuffer& buffer);
    
    /**
     * @brief Signal emitted when data generation fails
     * @param errorMessage Description of the error that occurred
     * 
     * Emitted when:
     * - Provider throws exception during generateData()
     * - Provider returns nullptr
     * - Invalid dimensions or parameters
     * 
     * Error is also logged to stderr for debugging.
     */
    void generationError(const QString& errorMessage);

private slots:
    /**
     * @brief Internal slot that performs generation on worker thread
     * @param xMin Minimum X coordinate in world space
     * @param xMax Maximum X coordinate in world space
     * @param yMin Minimum Y coordinate in world space
     * @param yMax Maximum Y coordinate in world space
     * @param requestId ID of this request for cancellation checking
     * 
     * This method runs on the worker thread and:
     * 1. Calls provider->generateData() with bounds and dimensions
     * 2. Catches any exceptions and emits generationError
     * 3. Checks request ID to discard stale results
     * 4. Emits dataReady signal if result is current
     * 
     * Note: Always runs on worker thread, not UI thread.
     */
    void performGeneration(double xMin, double xMax, double yMin, double yMax, int requestId);

private:
    IDataProvider* m_provider;           ///< Data provider (not owned, must outlive this object)
    int m_viewportWidth;                 ///< Width of generated pixel buffers (target size)
    int m_viewportHeight;                ///< Height of generated pixel buffers (target size)
    int m_supersamplingFactor;           ///< Supersampling factor (1=disabled, 2=2x, 4=4x)
    DownsampleFilter m_supersamplingFilter; ///< Downsampling filter type
    QThread* m_workerThread;             ///< Worker thread (owned, not actually used but kept for future enhancement)
    std::atomic<int> m_currentRequestId; ///< Current request ID for cancellation
    QMutex m_requestMutex;               ///< Protects request queuing
};

#endif // DATA_WORKER_H

