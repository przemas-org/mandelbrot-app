#ifndef DATA_REFRESH_MANAGER_H
#define DATA_REFRESH_MANAGER_H

#include <QObject>
#include <QTimer>
#include <QMutex>

// Forward declarations
class ViewportState;
struct AppConfig;

/**
 * @brief Manages debounced data refresh requests after user interaction stops
 * 
 * This class implements a debounce timer that detects when the user stops
 * interacting with the viewport (zooming/panning) and triggers a data refresh
 * request after a configured delay. The manager emits a Qt signal carrying the
 * current viewport bounds when refresh should occur.
 * 
 * Requirements (DAR-11):
 * - Use QTimer for debounce functionality
 * - Reset timer on each interaction event (cancel pending + restart)
 * - Cancel pending refresh without restarting
 * - Trigger immediate refresh (for testing/reset)
 * - Emit Qt signal when refresh should occur with viewport bounds
 * - Configure delay from AppConfig (default: 1500ms)
 * - Ensure only one refresh request can be pending at a time
 * - Thread-safe state management for pending requests
 * 
 * Thread Safety:
 * - All public methods are thread-safe via mutex protection
 * - QTimer operations are always performed on the UI thread
 * - ViewportState access uses its internal thread-safe methods
 * 
 * Usage Example:
 * @code
 * DataRefreshManager* manager = new DataRefreshManager(&viewportState, config, this);
 * connect(manager, &DataRefreshManager::refreshRequested,
 *         this, &MyClass::onRefreshRequested);
 * 
 * // On each interaction event (zoom/pan):
 * manager->resetTimer();
 * 
 * // When interaction stops, signal fires after delay:
 * // onRefreshRequested(xMin, xMax, yMin, yMax) will be called
 * @endcode
 */
class DataRefreshManager : public QObject {
    Q_OBJECT

public:
    /**
     * @brief Constructor initializing refresh manager with viewport state and config
     * @param viewportState Pointer to ViewportState for reading current bounds (not owned)
     * @param config Application configuration containing refresh delay setting
     * @param parent Parent QObject for Qt ownership hierarchy (optional)
     * 
     * Initializes:
     * - Debounce timer in single-shot mode
     * - Refresh delay from config.refreshDelayMs
     * - Connects timer timeout to internal slot
     * - No pending refresh initially
     */
    explicit DataRefreshManager(ViewportState* viewportState, 
                                const AppConfig& config, 
                                QObject* parent = nullptr);
    
    /**
     * @brief Destructor (QTimer is automatically cleaned up via parent ownership)
     */
    ~DataRefreshManager() override = default;
    
    /**
     * @brief Reset debounce timer (cancel pending refresh and restart timer)
     * 
     * Call this method on each user interaction event (zoom wheel, mouse move
     * during pan). This cancels any pending refresh and restarts the countdown.
     * 
     * Behavior:
     * - Stops any running timer
     * - Marks refresh as pending
     * - Starts new timer with configured delay
     * 
     * Thread-safe: Uses mutex to protect pending flag.
     * 
     * Example: Call after each zoom or pan operation
     * @code
     * viewportState.applyZoom(...);
     * refreshManager->resetTimer();  // Debounce the refresh
     * @endcode
     */
    void resetTimer();
    
    /**
     * @brief Cancel pending refresh without restarting timer
     * 
     * Stops the timer and clears the pending refresh flag. Use this when
     * you want to explicitly prevent a refresh from happening (e.g., when
     * closing the application or switching modes).
     * 
     * Thread-safe: Uses mutex to protect pending flag.
     */
    void cancelPendingRefresh();
    
    /**
     * @brief Trigger refresh immediately, bypassing the timer
     * 
     * This method cancels any pending timer and immediately triggers a
     * refresh by emitting the refreshRequested signal. Useful for:
     * - Testing (immediate verification)
     * - Explicit refresh button
     * - Reset/initialization that requires data
     * 
     * Thread-safe: Uses mutex to protect pending flag.
     */
    void triggerRefresh();
    
    /**
     * @brief Check if a refresh is currently pending
     * @return true if timer is running and refresh will occur, false otherwise
     * 
     * Thread-safe: Uses mutex to protect pending flag access.
     */
    bool hasPendingRefresh() const;

signals:
    /**
     * @brief Signal emitted when data refresh should occur
     * @param xMin Minimum X coordinate of current viewport bounds
     * @param xMax Maximum X coordinate of current viewport bounds
     * @param yMin Minimum Y coordinate of current viewport bounds
     * @param yMax Maximum Y coordinate of current viewport bounds
     * 
     * Connect this signal to your worker thread manager or data generation
     * component. The bounds represent the visible area at the time the timer
     * expired (not when resetTimer was called).
     * 
     * Note: This signal is emitted from the UI thread.
     */
    void refreshRequested(long double xMin, long double xMax, long double yMin, long double yMax);

private slots:
    /**
     * @brief Internal slot called when debounce timer expires
     * 
     * This method:
     * 1. Reads current viewport bounds from ViewportState (thread-safe)
     * 2. Clears the pending refresh flag
     * 3. Emits refreshRequested signal with bounds
     * 
     * Note: Always runs on UI thread (Qt event loop)
     */
    void onTimerTimeout();

private:
    ViewportState* m_viewportState;  ///< Pointer to ViewportState (not owned, must outlive this object)
    QTimer* m_debounceTimer;         ///< Debounce timer for refresh requests (owned)
    int m_delayMs;                   ///< Configured refresh delay in milliseconds
    mutable QMutex m_stateMutex;     ///< Protects m_hasPendingRefresh flag
    bool m_hasPendingRefresh;        ///< Flag indicating refresh is pending
};

#endif // DATA_REFRESH_MANAGER_H

