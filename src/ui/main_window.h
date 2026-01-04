#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>

// Forward declarations
struct AppConfig;
class IDataProvider;
class ViewportRenderer;
class QToolBar;
class QLabel;
class QPushButton;

/**
 * @brief Main application window containing OpenGL viewport and UI controls
 * 
 * This class provides the main window structure for the Dynamic Axis Rendering
 * application. It manages the ViewportRenderer as the central widget and provides
 * a menu bar and status bar for future UI controls and feedback.
 * 
 * Requirements (DAR-13, DAR-14):
 * - Fixed window size based on AppConfig viewport dimensions (non-resizable)
 * - Menu bar with File menu
 * - Toolbar with coordinate display and reset button (DAR-14)
 * - Status bar for displaying messages and errors
 * - Clean integration with ViewportRenderer
 * - Proper resource cleanup via Qt parent-child ownership
 * 
 * Window Layout:
 * - Menu Bar (top): File menu placeholder
 * - Toolbar: Coordinate display and reset button
 * - Central Widget: ViewportRenderer (OpenGL widget)
 * - Status Bar (bottom): Error messages and status updates
 * 
 * Component Ownership:
 * - MainWindow owns ViewportRenderer (Qt parent-child)
 * - ViewportRenderer owns DataRefreshManager and DataWorker
 * - All signal/slot connections managed internally
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    /**
     * @brief Constructor initializing main window with configuration and data provider
     * @param config Application configuration for viewport dimensions and settings
     * @param dataProvider Data provider for background generation (not owned, passed to ViewportRenderer)
     * @param parent Parent widget (optional, typically nullptr for main window)
     * 
     * Initialization:
     * - Sets window title to "Dynamic Axis Rendering"
     * - Creates ViewportRenderer as central widget
     * - Sets fixed window size from config (non-resizable)
     * - Creates menu bar with File menu placeholder
     * - Creates status bar for messages
     * - Connects error signals to status bar display
     */
    explicit MainWindow(const AppConfig& config, IDataProvider* dataProvider, QWidget* parent = nullptr);
    
    /**
     * @brief Destructor (Qt parent-child ownership handles cleanup automatically)
     */
    ~MainWindow() override = default;
    
    /**
     * @brief Get viewport renderer for testing and integration
     * @return Pointer to the viewport renderer central widget
     */
    ViewportRenderer* getViewportRenderer();
    
    /**
     * @brief Get viewport renderer for testing and integration (const version)
     * @return Const pointer to the viewport renderer central widget
     */
    const ViewportRenderer* getViewportRenderer() const;

private slots:
    /**
     * @brief Display error message in status bar
     * @param errorMessage Error message to display
     * 
     * Shows the error message in the status bar with appropriate styling.
     * The message persists until replaced by another message.
     */
    void displayErrorMessage(const QString& errorMessage);
    
    /**
     * @brief Update coordinate display with current viewport bounds
     * @param xMin Minimum X coordinate of visible area
     * @param xMax Maximum X coordinate of visible area
     * @param yMin Minimum Y coordinate of visible area
     * @param yMax Maximum Y coordinate of visible area
     * @param zoomLevel Current zoom level (1.0 = default, 2.0 = 2× magnification)
     * 
     * Formats and updates the coordinate label with 3 decimal places.
     * Format: "X: [xMin, xMax]  Y: [yMin, yMax]"
     * Also updates zoom level display.
     * Connected to ViewportRenderer::viewportStateChanged (DAR-14).
     */
    void updateCoordinateDisplay(long double xMin, long double xMax, long double yMin, long double yMax, long double zoomLevel);
    
    /**
     * @brief Handle reset button click
     * 
     * Resets the viewport to initial configuration:
     * - Calls ViewportRenderer::resetViewport()
     * - Triggers immediate data refresh
     * - Updates coordinate display
     * 
     * Connected to reset button clicked signal (DAR-14).
     */
    void handleResetButton();

private:
    /**
     * @brief Set up menu bar with placeholders
     * 
     * Creates a File menu with placeholder items for future functionality:
     * - Exit action (connected to window close)
     */
    void setupMenuBar();
    
    /**
     * @brief Set up status bar
     * 
     * Creates status bar for displaying messages and errors.
     * Initially shows "Ready" message.
     */
    void setupStatusBar();
    
    /**
     * @brief Set up toolbar with coordinate display and reset button
     * 
     * Creates toolbar with:
     * - Coordinate label showing current viewport bounds
     * - Reset button to restore initial view
     * - Proper spacing and layout (DAR-14)
     */
    void setupToolBar();

private:
    ViewportRenderer* m_viewportRenderer;  ///< Central OpenGL rendering widget (owned)
    QToolBar* m_toolbar;                   ///< Toolbar with controls (owned)
    QLabel* m_coordinateLabel;             ///< Coordinate display label (owned)
    QLabel* m_zoomLabel;                   ///< Zoom level display label (owned)
    QPushButton* m_resetButton;            ///< Reset view button (owned)
};

#endif // MAIN_WINDOW_H

