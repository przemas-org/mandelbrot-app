#include "data_worker.h"
#include "../rendering/downsampler.h"
#include <QMetaObject>
#include <QTimer>
#include <iostream>
#include <future>

DataWorker::DataWorker(IDataProvider* provider, 
                       int viewportWidth, 
                       int viewportHeight,
                       int supersamplingFactor,
                       DownsampleFilter supersamplingFilter,
                       QObject* parent)
    : QObject(parent)
    , m_provider(provider)
    , m_viewportWidth(viewportWidth)
    , m_viewportHeight(viewportHeight)
    , m_supersamplingFactor(supersamplingFactor)
    , m_supersamplingFilter(supersamplingFilter)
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

void DataWorker::requestGeneration(double xMin, double xMax, double yMin, double yMax) {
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

void DataWorker::setSupersamplingConfig(int factor, DownsampleFilter filter) {
    QMutexLocker locker(&m_requestMutex);
    m_supersamplingFactor = factor;
    m_supersamplingFilter = filter;
}

void DataWorker::performGeneration(double xMin, double xMax, double yMin, double yMax, int requestId) {
    // Check if this request is still current before starting
    if (requestId != m_currentRequestId.load()) {
        // Request was cancelled, don't proceed
        return;
    }
    
    try {
        // Calculate dimensions based on supersampling factor
        int generateWidth = m_viewportWidth * m_supersamplingFactor;
        int generateHeight = m_viewportHeight * m_supersamplingFactor;
        
        // Call data provider to generate pixel buffer at supersampled resolution
        std::unique_ptr<PixelBuffer> buffer = m_provider->generateData(
            xMin, xMax, yMin, yMax,
            generateWidth, generateHeight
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
        
        // Check dimensions match expected supersampled size
        if (buffer->getWidth() != generateWidth || buffer->getHeight() != generateHeight) {
            QString errorMsg = QString("Generated buffer dimensions (%1×%2) don't match expected supersampled size (%3×%4)")
                .arg(buffer->getWidth()).arg(buffer->getHeight())
                .arg(generateWidth).arg(generateHeight);
            std::cerr << "Error: " << errorMsg.toStdString() << std::endl;
            
            // Emit error signal from UI thread
            QMetaObject::invokeMethod(this, [this, errorMsg]() {
                emit generationError(errorMsg);
            }, Qt::QueuedConnection);
            return;
        }
        
        // Apply downsampling if supersampling is enabled
        PixelBuffer finalBuffer;
        if (m_supersamplingFactor > 1) {
            // Downsample to target viewport size
            finalBuffer = Downsampler::downsample(*buffer, m_supersamplingFactor, m_supersamplingFilter);
            
            // Validate downsampled buffer dimensions
            if (finalBuffer.getWidth() != m_viewportWidth || finalBuffer.getHeight() != m_viewportHeight) {
                QString errorMsg = QString("Downsampled buffer dimensions (%1×%2) don't match viewport size (%3×%4)")
                    .arg(finalBuffer.getWidth()).arg(finalBuffer.getHeight())
                    .arg(m_viewportWidth).arg(m_viewportHeight);
                std::cerr << "Error: " << errorMsg.toStdString() << std::endl;
                
                // Emit error signal from UI thread
                QMetaObject::invokeMethod(this, [this, errorMsg]() {
                    emit generationError(errorMsg);
                }, Qt::QueuedConnection);
                return;
            }
        } else {
            // No supersampling, use buffer as-is
            finalBuffer = *buffer;
        }
        
        // Success - emit the final buffer from UI thread
        QMetaObject::invokeMethod(this, [this, finalBuffer]() {
            emit dataReady(finalBuffer);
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

