#include "main_window.h"
#include "../config.h"
#include "../rendering/viewport_renderer.h"
#include "../data/data_provider.h"
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QStatusBar>
#include <stdexcept>

MainWindow::MainWindow(const AppConfig& config, IDataProvider* dataProvider, QWidget* parent)
    : QMainWindow(parent)
    , m_viewportRenderer(nullptr)
{
    // Set window title
    setWindowTitle("Dynamic Axis Rendering");
    
    // Create ViewportRenderer as central widget
    // ViewportRenderer constructor may throw if OpenGL initialization fails
    try {
        m_viewportRenderer = new ViewportRenderer(this, config, dataProvider);
        setCentralWidget(m_viewportRenderer);
    } catch (const std::exception& e) {
        // Re-throw to be caught in main.cpp
        throw;
    }
    
    // Set fixed window size from configuration (non-resizable)
    // Use viewport dimensions for the central widget area
    setFixedSize(config.viewportWidth, config.viewportHeight);
    
    // Set up menu bar and status bar
    setupMenuBar();
    setupStatusBar();
    
    // Connect ViewportRenderer error signals to status bar
    // Note: ViewportRenderer has a private slot onGenerationError that handles
    // DataWorker errors internally. We can connect to any future public error
    // signals here if needed for UI feedback.
    // For now, errors are logged to stderr by ViewportRenderer::onGenerationError
}

ViewportRenderer* MainWindow::getViewportRenderer() {
    return m_viewportRenderer;
}

const ViewportRenderer* MainWindow::getViewportRenderer() const {
    return m_viewportRenderer;
}

void MainWindow::displayErrorMessage(const QString& errorMessage) {
    // Display error in status bar with persistent message
    statusBar()->showMessage(QString("Error: %1").arg(errorMessage));
}

void MainWindow::setupMenuBar() {
    // Create File menu with placeholder items
    QMenu* fileMenu = menuBar()->addMenu(tr("&File"));
    
    // Add Exit action
    QAction* exitAction = new QAction(tr("E&xit"), this);
    exitAction->setShortcut(QKeySequence::Quit);
    exitAction->setStatusTip(tr("Exit the application"));
    connect(exitAction, &QAction::triggered, this, &QMainWindow::close);
    fileMenu->addAction(exitAction);
    
    // Placeholder for future menu items
    // Future: Add menu items for:
    // - Load configuration
    // - Save screenshot
    // - Settings/preferences
    // - Help/About
}

void MainWindow::setupStatusBar() {
    // Create status bar (Qt automatically adds it to the window)
    statusBar()->showMessage(tr("Ready"));
}

