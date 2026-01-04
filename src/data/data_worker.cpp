#include "data_worker.h"
#include <QMetaObject>
#include <QTimer>
#include <iostream>
#include <future>

DataWorker::DataWorker(IDataProvider* provider, 
                       int viewportWidth, 
                       int viewportHeight,
                       QObject* parent)
    : QObject(parent)
    , m_provider(provider)
    , m_viewportWidth(viewportWidth)
    , m_viewportHeight(viewportHeight)
    , m_workerThread(new QThread())
    , m_currentRequestId(0)
{
    // Start the worker thread (kept for future enhancement, currently using std::async)
    m_workerThread->start();
}

DataWorker::~DataWorker() {
    // Request thread termination
    m_workerThread->quit();
    
    // Wait for thread to finish (with timeout for safety)
    if (!m_workerThread->wait(5000)) {
        std::cerr << "Warning: Worker thread did not finish within timeout, forcing termination" << std::endl;
        m_workerThread->terminate();
        m_workerThread->wait();
    }
    
    // Delete the thread
    delete m_workerThread;
}

void DataWorker::requestGeneration(long double xMin, long double xMax, long double yMin, long double yMax) {
    QMutexLocker locker(&m_requestMutex);
    
    // Increment request ID to invalidate any in-flight requests
    int newRequestId = ++m_currentRequestId;
    
    // Launch generation on worker thread using std::async
    // Note: This may result in multiple concurrent executions, but the request ID
    // mechanism ensures only the most recent result is emitted
    (void)std::async(std::launch::async, [this, xMin, xMax, yMin, yMax, newRequestId]() {
        performGeneration(xMin, xMax, yMin, yMax, newRequestId);
    });
}

void DataWorker::cancelCurrentRequest() {
    // Increment request ID to mark current request as stale
    ++m_currentRequestId;
}

void DataWorker::setViewportDimensions(int width, int height) {
    QMutexLocker locker(&m_requestMutex);
    m_viewportWidth = width;
    m_viewportHeight = height;
}

void DataWorker::performGeneration(long double xMin, long double xMax, long double yMin, long double yMax, int requestId) {
    // Check if this request is still current before starting
    if (requestId != m_currentRequestId.load()) {
        // Request was cancelled, don't proceed
        return;
    }
    
    try {
        // Call data provider to generate pixel buffer
        std::unique_ptr<PixelBuffer> buffer = m_provider->generateData(
            xMin, xMax, yMin, yMax,
            m_viewportWidth, m_viewportHeight
        );
        
        // Check if request is still current after generation
        if (requestId != m_currentRequestId.load()) {
            // Request was cancelled while we were generating, discard result
            return;
        }
        
        // Check if generation failed (provider returned nullptr)
        if (!buffer) {
            QString errorMsg = QString("Data provider returned nullptr for bounds [%1, %2] × [%3, %4]")
                .arg(xMin).arg(xMax).arg(yMin).arg(yMax);
            std::cerr << "Error: " << errorMsg.toStdString() << std::endl;
            
            // Emit error signal from UI thread
            QMetaObject::invokeMethod(this, [this, errorMsg]() {
                emit generationError(errorMsg);
            }, Qt::QueuedConnection);
            return;
        }
        
        // Validate the buffer
        QString validationError;
        if (!buffer->validate(validationError)) {
            QString errorMsg = QString("Generated buffer validation failed: %1").arg(validationError);
            std::cerr << "Error: " << errorMsg.toStdString() << std::endl;
            
            // Emit error signal from UI thread
            QMetaObject::invokeMethod(this, [this, errorMsg]() {
                emit generationError(errorMsg);
            }, Qt::QueuedConnection);
            return;
        }
        
        // Check dimensions match
        if (buffer->getWidth() != m_viewportWidth || buffer->getHeight() != m_viewportHeight) {
            QString errorMsg = QString("Generated buffer dimensions (%1×%2) don't match expected (%3×%4)")
                .arg(buffer->getWidth()).arg(buffer->getHeight())
                .arg(m_viewportWidth).arg(m_viewportHeight);
            std::cerr << "Error: " << errorMsg.toStdString() << std::endl;
            
            // Emit error signal from UI thread
            QMetaObject::invokeMethod(this, [this, errorMsg]() {
                emit generationError(errorMsg);
            }, Qt::QueuedConnection);
            return;
        }
        
        // Success - emit the buffer from UI thread
        // Create a copy to capture in lambda
        PixelBuffer bufferCopy = *buffer;
        QMetaObject::invokeMethod(this, [this, bufferCopy]() {
            emit dataReady(bufferCopy);
        }, Qt::QueuedConnection);
        
    } catch (const std::exception& e) {
        // Catch standard exceptions
        QString errorMsg = QString("Exception during data generation: %1").arg(e.what());
        std::cerr << "Error: " << errorMsg.toStdString() << std::endl;
        
        // Emit error signal from UI thread
        QMetaObject::invokeMethod(this, [this, errorMsg]() {
            emit generationError(errorMsg);
        }, Qt::QueuedConnection);
        
    } catch (...) {
        // Catch any other exceptions
        QString errorMsg = "Unknown exception during data generation";
        std::cerr << "Error: " << errorMsg.toStdString() << std::endl;
        
        // Emit error signal from UI thread
        QMetaObject::invokeMethod(this, [this, errorMsg]() {
            emit generationError(errorMsg);
        }, Qt::QueuedConnection);
    }
}

