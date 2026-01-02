#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>

// Forward declarations
struct AppConfig;
class IDataProvider;
class ViewportRenderer;

/**
 * @brief Main application window containing OpenGL viewport and UI controls
 * 
 * This class provides the main window structure for the Dynamic Axis Rendering
 * application. It manages the ViewportRenderer as the central widget and provides
 * a menu bar and status bar for future UI controls and feedback.
 * 
 * Requirements (DAR-13):
 * - Fixed window size based on AppConfig viewport dimensions (non-resizable)
 * - Menu bar with placeholder for future controls
 * - Status bar for displaying messages and errors
 * - Clean integration with ViewportRenderer
 * - Proper resource cleanup via Qt parent-child ownership
 * 
 * Window Layout:
 * - Menu Bar (top): File menu placeholder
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

private:
    ViewportRenderer* m_viewportRenderer;  ///< Central OpenGL rendering widget (owned)
};

#endif // MAIN_WINDOW_H

