#include "main_window.h"
#include "../config.h"
#include "../rendering/viewport_renderer.h"
#include "../data/data_provider.h"
#include "../interaction/viewport_state.h"
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QStatusBar>
#include <QToolBar>
#include <QLabel>
#include <QPushButton>
#include <stdexcept>

MainWindow::MainWindow(const AppConfig& config, IDataProvider* dataProvider, QWidget* parent)
    : QMainWindow(parent)
    , m_viewportRenderer(nullptr)
    , m_toolbar(nullptr)
    , m_coordinateLabel(nullptr)
    , m_zoomLabel(nullptr)
    , m_resetButton(nullptr)
{
    // Set window title
    setWindowTitle("Dynamic Axis Rendering");
    
    // Create ViewportRenderer as central widget
    // ViewportRenderer constructor may throw if OpenGL initialization fails
    try {
        m_viewportRenderer = new ViewportRenderer(this, config, dataProvider);
        setCentralWidget(m_viewportRenderer);
        
        // Set central widget size to match desired viewport dimensions
        // This ensures the viewport itself is the configured size,
        // and Qt will size the window to accommodate decorations
        m_viewportRenderer->setMinimumSize(config.viewportWidth, config.viewportHeight);
        m_viewportRenderer->setMaximumSize(config.viewportWidth, config.viewportHeight);
    } catch (const std::exception& e) {
        // Re-throw to be caught in main.cpp
        throw;
    }
    
    // Set up menu bar, toolbar, and status bar
    setupMenuBar();
    setupToolBar();
    setupStatusBar();
    
    // Connect ViewportRenderer signals to MainWindow slots (DAR-14)
    connect(m_viewportRenderer, &ViewportRenderer::viewportStateChanged,
            this, &MainWindow::updateCoordinateDisplay);
    
    // Initialize coordinate display with initial bounds from config (zoom level = 1.0)
    updateCoordinateDisplay(config.initialXMin, config.initialXMax, 
                           config.initialYMin, config.initialYMax, 1.0);
    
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

void MainWindow::setupToolBar() {
    // Create toolbar (DAR-14)
    m_toolbar = addToolBar(tr("Controls"));
    m_toolbar->setMovable(false);  // Keep toolbar fixed in position
    
    // Create coordinate display label
    m_coordinateLabel = new QLabel(this);
    m_coordinateLabel->setMinimumWidth(400);  // Prevent layout jumping during updates
    m_coordinateLabel->setStyleSheet("QLabel { padding: 5px; }");
    m_coordinateLabel->setToolTip(tr("Current viewport coordinate bounds"));
    m_coordinateLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_toolbar->addWidget(m_coordinateLabel);
    
    // Add spacer for better layout
    QWidget* spacer1 = new QWidget(this);
    spacer1->setMinimumWidth(20);
    m_toolbar->addWidget(spacer1);
    
    // Create zoom level display label
    m_zoomLabel = new QLabel(this);
    m_zoomLabel->setMinimumWidth(100);  // Prevent layout jumping during updates
    m_zoomLabel->setStyleSheet("QLabel { padding: 5px; }");
    m_zoomLabel->setToolTip(tr("Current zoom level"));
    m_toolbar->addWidget(m_zoomLabel);
    
    // Add spacer for better layout
    QWidget* spacer2 = new QWidget(this);
    spacer2->setMinimumWidth(20);
    m_toolbar->addWidget(spacer2);
    
    // Create reset button
    m_resetButton = new QPushButton(tr("Reset View"), this);
    m_resetButton->setToolTip(tr("Reset viewport to initial configuration"));
    m_resetButton->setStyleSheet("QPushButton { padding: 5px 15px; }");
    connect(m_resetButton, &QPushButton::clicked, this, &MainWindow::handleResetButton);
    m_toolbar->addWidget(m_resetButton);
}

void MainWindow::updateCoordinateDisplay(long double xMin, long double xMax, long double yMin, long double yMax, long double zoomLevel) {
    // Format coordinates with 3 decimal places (DAR-14)
    QString coordText = QString("X: [%1, %2]  Y: [%3, %4]")
        .arg(xMin, 0, 'f', 16)
        .arg(xMax, 0, 'f', 16)
        .arg(yMin, 0, 'f', 16)
        .arg(yMax, 0, 'f', 16);
    
    m_coordinateLabel->setText(coordText);
    
    // Format zoom level with 2 decimal places
    QString zoomText = QString("Zoom: %1×").arg(zoomLevel, 0, 'f', 2);
    m_zoomLabel->setText(zoomText);
}

void MainWindow::handleResetButton() {
    // Reset viewport to initial configuration (DAR-14)
    if (m_viewportRenderer) {
        m_viewportRenderer->resetViewport();
    }
}

