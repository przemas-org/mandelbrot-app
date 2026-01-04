#include "data_refresh_manager.h"
#include "../interaction/viewport_state.h"
#include "../config.h"

DataRefreshManager::DataRefreshManager(ViewportState* viewportState, 
                                       const AppConfig& config, 
                                       QObject* parent)
    : QObject(parent)
    , m_viewportState(viewportState)
    , m_debounceTimer(nullptr)
    , m_delayMs(config.refreshDelayMs)
    , m_hasPendingRefresh(false)
{
    // Validate that viewportState pointer is not null
    if (!m_viewportState) {
        throw std::invalid_argument("DataRefreshManager: viewportState cannot be null");
    }
    
    // Create debounce timer (owned by this object via parent relationship)
    m_debounceTimer = new QTimer(this);
    
    // Configure timer for single-shot mode (fires once then stops)
    m_debounceTimer->setSingleShot(true);
    
    // Connect timer timeout signal to our internal slot
    connect(m_debounceTimer, &QTimer::timeout, this, &DataRefreshManager::onTimerTimeout);
}

void DataRefreshManager::resetTimer() {
    QMutexLocker lock(&m_stateMutex);
    
    // Stop any currently running timer
    // Note: QTimer::stop() is safe to call even if timer is not running
    m_debounceTimer->stop();
    
    // Mark that a refresh will be pending
    m_hasPendingRefresh = true;
    
    // Start the timer with configured delay
    // When it expires, onTimerTimeout() will be called
    m_debounceTimer->start(m_delayMs);
}

void DataRefreshManager::cancelPendingRefresh() {
    QMutexLocker lock(&m_stateMutex);
    
    // Stop the timer
    m_debounceTimer->stop();
    
    // Clear the pending refresh flag
    m_hasPendingRefresh = false;
}

void DataRefreshManager::triggerRefresh() {
    {
        QMutexLocker lock(&m_stateMutex);
        
        // Stop any pending timer
        m_debounceTimer->stop();
        
        // Clear pending flag (we're triggering immediately, not pending)
        m_hasPendingRefresh = false;
    }
    // Release mutex before calling onTimerTimeout to avoid potential deadlock
    // and to allow proper signal emission without holding locks
    
    // Immediately trigger the refresh by calling the timeout handler
    onTimerTimeout();
}

bool DataRefreshManager::hasPendingRefresh() const {
    QMutexLocker lock(&m_stateMutex);
    return m_hasPendingRefresh;
}

void DataRefreshManager::onTimerTimeout() {
    // Read current viewport bounds from ViewportState
    // ViewportState::getCurrentBounds() is thread-safe (uses internal mutex)
    long double xMin, xMax, yMin, yMax;
    m_viewportState->getCurrentBounds(xMin, xMax, yMin, yMax);
    
    // Clear the pending refresh flag
    {
        QMutexLocker lock(&m_stateMutex);
        m_hasPendingRefresh = false;
    }
    
    // Emit signal with the current viewport bounds
    // Qt's signal/slot mechanism handles thread safety via queued connections
    // if the receiver is in a different thread
    emit refreshRequested(xMin, xMax, yMin, yMax);
}

