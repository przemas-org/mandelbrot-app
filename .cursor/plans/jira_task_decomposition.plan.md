# JIRA Task Decomposition for Dynamic Axis Rendering Application

## Overview

This decomposition breaks down the Dynamic Axis Rendering feature into 15 implementable JIRA tasks, organized by architectural layers. Each task includes implementation details, testing requirements, and dependencies.---

## DAR-1: Project Setup and Build Configuration

**Summary:** Configure CMake build system and Qt6 dependencies for the application**Description:**You need to set up the complete build infrastructure for a Qt6-based OpenGL application on Linux.Implementation Requirements:

- Update `CMakeLists.txt` to include all required Qt6 components: Core, Widgets, OpenGLWidgets, OpenGL
- Configure C++17 or later standard
- Set up proper include directories and linking
- Add compiler flags for warnings and optimization
- Update `conanfile.py` if additional dependencies are needed for threading support
- Ensure the project compiles with a minimal Qt application skeleton

Acceptance Criteria:

- Project builds successfully with CMake
- All Qt6 dependencies are properly linked
- Build produces an executable that can launch a basic Qt application window
- No linker errors related to Qt or OpenGL symbols

Testing Requirements:

- Build verification: Successful compilation on Linux
- Basic smoke test: Executable runs without crashes

Dependencies: None (Foundation task)---

## DAR-2: Application Configuration System

**Summary:** Implement configuration structure and loading mechanism**Description:**You need to create a configuration system that manages all application parameters as specified in the design document (Section 6.2).Implementation Requirements:

- Create `AppConfig` struct with the following fields:
- Viewport settings: `viewportWidth`, `viewportHeight` (default: 800x800)
- Coordinate system: `initialXMin`, `initialXMax`, `initialYMin`, `initialYMax` (defaults: X[-2.0, 1.0], Y[-1.5, 1.5])
- Zoom settings: `zoomStepFactor` (default: 4.0), `minZoomLevel` (default: 0.1), `maxZoomLevel` (default: 10000.0)
- Refresh settings: `refreshDelayMs` (default: 1500)
- Implement validation logic for configuration values (ensure min < max, positive dimensions, valid zoom ranges)
- Create header file `config.h` and implementation file `config.cpp` in `src/` directory
- Add methods to load from default values
- Include error handling that prints validation errors to stderr

Acceptance Criteria:

- Configuration struct compiles and links successfully
- Default values match specification exactly
- Validation catches invalid configurations (e.g., invalid coordinate bounds, negative dimensions)
- Configuration can be instantiated and used throughout the application

Testing Requirements:

- Unit tests for configuration validation logic
- Test cases: valid config, invalid coordinate bounds, negative dimensions, invalid zoom ranges

Dependencies: DAR-1---

## DAR-3: PixelBuffer Data Structure

**Summary:** Implement thread-safe pixel buffer container for RGB data**Description:**You need to create a thread-safe container for RGB pixel data that will be shared between the rendering thread and worker threads.Implementation Requirements:

- Create `PixelBuffer` class in `src/data/pixel_buffer.h` and `src/data/pixel_buffer.cpp`
- Store RGB data as `std::vector<uint8_t>` with 3 bytes per pixel (RGB triplets)
- Include width and height dimensions as member variables
- Add timestamp field for version tracking
- Implement thread-safe data replacement using `std::mutex` or Qt's threading primitives
- Provide const access methods: `getData()`, `getWidth()`, `getHeight()`, `getTimestamp()`
- Implement copy/move constructors and assignment operators properly
- Add size validation (ensure vector size = width * height * 3)
- Include memory allocation validation with error reporting

Acceptance Criteria:

- PixelBuffer class compiles and links
- Thread-safe access confirmed (no data races)
- Proper memory management (no leaks, handles large buffers)
- Size validation catches dimension mismatches
- Supports buffers up to 8192x8192 pixels

Testing Requirements:

- Unit tests for buffer creation, data access, dimension validation
- Thread safety tests: concurrent read/write operations from multiple threads
- Memory tests: allocation/deallocation, large buffer handling
- Edge cases: zero-size buffers, mismatched dimensions

Dependencies: DAR-1---

## DAR-4: Data Provider Interface and Mock Implementation

**Summary:** Create abstract data provider interface and mock implementation for testing**Description:**You need to implement the data provider abstraction layer that allows pluggable data generation implementations.Implementation Requirements:

- Create `IDataProvider` abstract interface in `src/data/data_provider.h`:
- Pure virtual method: `generateData(double xMin, double xMax, double yMin, double yMax, int width, int height)`
- Return type: `std::unique_ptr<PixelBuffer>` or error status
- Create `MockDataProvider` implementation in `src/data/mock_data_provider.h` and `src/data/mock_data_provider.cpp`:
- Generate test patterns: gradients, checkerboards, coordinate-based colors
- Pattern should vary based on coordinate bounds to visualize zoom/pan
- Simulate processing delay (e.g., 100-500ms using `std::this_thread::sleep_for`)
- Handle edge cases: return nullptr on allocation failure
- Implement error handling: catch exceptions, log to stderr without crashing
- Make thread-safe for concurrent calls

Acceptance Criteria:

- Interface compiles with clear pure virtual methods
- MockDataProvider generates visually distinct patterns for different coordinate bounds
- Processing delay is observable but doesn't block UI thread (to be verified in integration)
- Error conditions return nullptr and log to stderr
- Generated buffers have correct dimensions and valid RGB data

Testing Requirements:

- Unit tests for MockDataProvider pattern generation
- Verify different coordinate ranges produce different patterns
- Test error handling: invalid dimensions, null checks
- Performance test: confirm generation completes in reasonable time (<5s for 800x800)

Dependencies: DAR-3---

## DAR-5: OpenGL Widget Base Implementation

**Summary:** Implement QOpenGLWidget subclass with basic rendering capability**Description:**You need to create the core OpenGL rendering widget that will display pixel buffers using GPU acceleration.Implementation Requirements:

- Create `ViewportRenderer` class in `src/rendering/viewport_renderer.h` and `src/rendering/viewport_renderer.cpp`
- Inherit from `QOpenGLWidget` and `QOpenGLFunctions` (or use QOpenGLFunctions_3_3_Core for OpenGL 3.3)
- Override these methods:
- `initializeGL()`: Initialize OpenGL context, check version (require OpenGL 3.3+), print error and exit if initialization fails
- `paintGL()`: Render textured quad with current pixel buffer
- `resizeGL(int w, int h)`: Handle viewport resizing (though window is fixed-size initially)
- Initialize OpenGL state: enable texturing, set clear color
- Add error checking for OpenGL initialization: print to stderr and throw exception if version < 3.3
- Create methods to receive pixel buffer updates: `updatePixelBuffer(const PixelBuffer& buffer)`

Acceptance Criteria:

- Widget displays within Qt application window
- OpenGL context initializes successfully on Linux with OpenGL 3.3+
- Initialization failure prints error and prevents rendering (application should exit gracefully)
- Widget can be resized and refreshed without crashes
- Basic clear color rendering works

Testing Requirements:

- Manual testing: Widget displays in window and clears to background color
- Error handling test: Simulate OpenGL init failure (if possible)
- No automated unit tests required for OpenGL context (manual verification sufficient)

Dependencies: DAR-1, DAR-3---

## DAR-6: Shader and Texture Management

**Summary:** Implement OpenGL shader program and texture handling for pixel buffer rendering**Description:**You need to create the OpenGL shader pipeline and texture management system to render pixel buffers with bilinear interpolation.Implementation Requirements:

- Create GLSL vertex and fragment shaders in the `ViewportRenderer` class:
- Vertex shader: Transform quad vertices using model-view-projection matrix
- Fragment shader: Sample texture with bilinear interpolation
- Implement texture creation and updates in `ViewportRenderer`:
- Create OpenGL texture object (GL_TEXTURE_2D)
- Set texture parameters: GL_LINEAR filtering for bilinear interpolation, GL_CLAMP_TO_EDGE wrapping
- Upload RGB pixel data using `glTexImage2D` or `glTexSubImage2D`
- Create quad geometry (two triangles forming a rectangle) for texture mapping
- Add transformation matrix support (will be populated by coordinate mapper in DAR-7)
- Implement efficient texture updates when new pixel data arrives
- Add OpenGL error checking after each GL call during development

Acceptance Criteria:

- Textured quad renders correctly with uploaded pixel buffer
- Bilinear interpolation is visible when zooming (smooth scaling)
- Texture updates work without memory leaks or corruption
- Shader compiles and links successfully on Linux
- Performance: Texture upload for 800x800 buffer completes in <16ms (60 FPS target)

Testing Requirements:

- Manual testing: Upload test pattern buffer, verify it displays correctly
- Visual test: Zoom in to confirm bilinear interpolation (smooth vs pixelated)
- Performance test: Measure texture update time for various buffer sizes
- Memory test: Multiple texture updates don't leak memory

Dependencies: DAR-5---

## DAR-7: Coordinate Mapper and Transformations

**Summary:** Implement coordinate system transformations between screen space and world coordinates**Description:**You need to create the coordinate mapping system that translates between pixel coordinates, viewport space, and the Cartesian coordinate system.Implementation Requirements:

- Create `CoordinateMapper` class in `src/rendering/coordinate_mapper.h` and `src/rendering/coordinate_mapper.cpp`
- Implement these core methods:
- `screenToWorld(int screenX, int screenY)`: Convert screen pixel coordinates to world coordinates
- `worldToScreen(double worldX, double worldY)`: Convert world coordinates to screen pixels
- `calculateViewMatrix(const ViewportState& state)`: Generate OpenGL transformation matrix
- `validateBounds(double xMin, double xMax, double yMin, double yMax)`: Ensure coordinate bounds are valid
- Support zoom and pan transformations:
- Apply zoom factor to coordinate ranges
- Apply pan offset while constraining to initial boundaries
- Use double precision for all coordinate calculations to avoid precision loss at high zoom levels
- Integrate with shader transformation matrix from DAR-6

Acceptance Criteria:

- Screen-to-world and world-to-screen conversions are mathematically correct (invertible)
- Default coordinate range X[-2.0, 1.0], Y[-1.5, 1.5] maps correctly to 800x800 pixel viewport
- Zoom transformations maintain coordinate precision at 10000x magnification
- Pan constraints prevent viewing outside initial coordinate boundaries
- Transformation matrix correctly renders in OpenGL shader

Testing Requirements:

- Unit tests for coordinate conversions (screen↔world round-trip accuracy)
- Test cases: center point, corners, edge cases (negative coordinates, extreme zoom)
- Validation tests: invalid bounds (min > max), boundary constraint enforcement
- Precision tests: verify no significant floating-point errors at 10000x zoom

Dependencies: DAR-2, DAR-6---

## DAR-8: Viewport State Management

**Summary:** Implement viewport state container tracking zoom, pan, and interaction mode**Description:**You need to create the state management system that tracks the current viewport configuration and interaction mode.Implementation Requirements:

- Create `ViewportState` class in `src/interaction/viewport_state.h` and `src/interaction/viewport_state.cpp`
- Store these state variables:
- Current world coordinate bounds: `xMin`, `xMax`, `yMin`, `yMax`
- Zoom level multiplier (relative to initial view)
- Pan offset in world coordinates
- Interaction state enum: `IDLE`, `ZOOMING`, `PANNING`
- Implement state update methods:
- `applyZoom(double factor, double centerX, double centerY)`: Zoom centered on point
- `applyPan(double deltaX, double deltaY)`: Pan with boundary constraints
- `reset()`: Return to initial configuration
- `getCurrentBounds()`: Get current coordinate boundaries
- Add thread-safe access using mutex (state will be read by worker threads)
- Initialize with default values from `AppConfig`
- Implement boundary constraint validation (pan cannot exceed initial bounds)

Acceptance Criteria:

- State correctly tracks zoom and pan transformations
- Zoom maintains center point (cursor position) during magnification
- Pan respects initial coordinate boundaries (cannot pan outside X[-2.0, 1.0], Y[-1.5, 1.5])
- Thread-safe concurrent access from UI and worker threads
- Reset returns to exact initial state

Testing Requirements:

- Unit tests for zoom calculations (verify center point preservation)
- Unit tests for pan constraints (verify boundary clamping)
- Unit tests for reset functionality
- Thread safety tests: concurrent reads/writes
- Edge cases: extreme zoom levels (0.1x, 10000x), pan at boundaries

Dependencies: DAR-2, DAR-7---

## DAR-9: Zoom Interaction Implementation

**Summary:** Implement mouse wheel zoom interaction with discrete levels**Description:**You need to implement the interactive zoom functionality triggered by mouse wheel events, with zoom centered on the cursor position.Implementation Requirements:

- Extend `ViewportRenderer` to handle `wheelEvent(QWheelEvent* event)`
- Implement discrete zoom levels with configurable step factor (default: 4x from AppConfig)
- Calculate cursor position in world coordinates using `CoordinateMapper`
- Apply zoom transformation to `ViewportState`, maintaining cursor position as zoom center
- Enforce zoom range limits: 0.1x to 10000x magnification (from AppConfig)
- Trigger repaint after zoom update
- Integrate with coordinate transformation system from DAR-7
- Ensure smooth visual feedback (interpolated rendering) during zoom

Acceptance Criteria:

- Mouse wheel scroll zooms in (up) and out (down)
- Zoom is centered on cursor position (point under cursor remains stationary)
- Discrete zoom steps match configured step factor (4x by default)
- Zoom range constraints enforced (0.1x to 10000x)
- Rendering updates immediately with interpolated display
- Performance: Zoom response feels instant (<16ms per frame at 60 FPS)

Testing Requirements:

- Manual functional testing: Verify zoom direction, center point, and range limits
- Unit tests for zoom calculation logic (mock wheel events)
- Edge case tests: Zoom at boundaries, maximum/minimum zoom levels
- Performance test: Frame time during rapid zoom operations
- No unit tests for actual Qt events (integration testing sufficient)

Dependencies: DAR-7, DAR-8, DAR-6---

## DAR-10: Pan Interaction Implementation

**Summary:** Implement click-and-drag panning with mouse**Description:**You need to implement interactive panning functionality with click-and-drag mouse interaction.Implementation Requirements:

- Override these methods in `ViewportRenderer`:
- `mousePressEvent(QMouseEvent* event)`: Initiate pan (left button), record starting position
- `mouseMoveEvent(QMouseEvent* event)`: Update pan during drag, calculate delta from last position
- `mouseReleaseEvent(QMouseEvent* event)`: End pan operation
- Update `ViewportState` interaction mode (IDLE ↔ PANNING)
- Calculate pan delta in world coordinates using `CoordinateMapper`
- Apply pan with boundary constraints (cannot pan outside initial coordinate range)
- Trigger repaint on each move event for smooth dragging
- Change cursor to indicate panning mode (e.g., open/closed hand cursor)
- Ensure smooth, lag-free dragging at 60 FPS

Acceptance Criteria:

- Click-and-drag pans the viewport smoothly
- Pan is constrained to initial coordinate boundaries (X[-2.0, 1.0], Y[-1.5, 1.5])
- Cursor indicates pan mode visually
- Pan works at all zoom levels
- Release ends panning and returns to idle state
- Performance: Dragging maintains 60 FPS

Testing Requirements:

- Manual functional testing: Verify pan direction, boundary constraints, cursor feedback
- Unit tests for pan calculation logic (mock mouse events, verify delta calculations)
- Edge case tests: Pan at boundaries, rapid direction changes
- Performance test: Frame time during continuous dragging
- No unit tests for actual Qt events (integration testing sufficient)

Dependencies: DAR-7, DAR-8, DAR-6---

## DAR-11: Data Refresh Manager with Debounce Timer

**Summary:** Implement debounce timer to detect interaction stop and trigger data refresh**Description:**You need to create the refresh management system that detects when the user stops interacting and triggers a data refresh request after a configured delay.Implementation Requirements:

- Create `DataRefreshManager` class in `src/data/data_refresh_manager.h` and `src/data/data_refresh_manager.cpp`
- Use `QTimer` for debounce functionality
- Implement these methods:
- `resetTimer()`: Cancel pending refresh and restart timer (called on each interaction event)
- `cancelPendingRefresh()`: Cancel timer without restarting
- `triggerRefresh()`: Immediately trigger refresh (for testing/reset)
- Connect timer timeout to refresh trigger
- Emit Qt signal when refresh should occur, carrying current viewport bounds
- Configure delay from `AppConfig` (default: 1500ms)
- Ensure only one refresh request can be pending at a time
- Thread-safe state management for pending requests

Acceptance Criteria:

- Timer resets on each zoom or pan interaction
- Refresh triggers only after user stops interacting for configured delay (1.5s default)
- Rapid interactions don't trigger multiple refreshes
- Timer can be cancelled if new interaction starts
- Signal emits correct viewport bounds (xMin, xMax, yMin, yMax) from ViewportState

Testing Requirements:

- Unit tests: Timer behavior with mock interactions (reset, cancel, trigger)
- Timing tests: Verify delay duration matches configuration
- Integration test: Rapid zoom/pan sequence triggers only one refresh after stopping
- Edge cases: Cancel during countdown, multiple rapid resets

Dependencies: DAR-2, DAR-8---

## DAR-12: Worker Thread Infrastructure

**Summary:** Implement background worker thread for data generation**Description:**You need to create the worker thread system that executes data provider callbacks without blocking the UI thread.Implementation Requirements:

- Create `DataWorker` class in `src/data/data_worker.h` and `src/data/data_worker.cpp`
- Inherit from `QThread` or use `QThreadPool` with `QRunnable`
- Implement these capabilities:
- Execute `IDataProvider::generateData()` on background thread
- Pass viewport bounds and buffer dimensions to provider
- Handle cancellation of in-flight requests when new interaction starts
- Emit Qt signal with resulting PixelBuffer when generation completes
- Thread-safe communication using Qt signals/slots
- Connect to `DataRefreshManager` timer signal to start work
- Connect completion signal to `ViewportRenderer` to update texture
- Implement error handling: Catch exceptions from provider, emit error signal, log to stderr
- Ensure worker thread doesn't interfere with UI responsiveness

Acceptance Criteria:

- Data generation executes on background thread (UI remains responsive during generation)
- Completed buffers are delivered to UI thread via signal/slot mechanism
- In-flight requests can be cancelled when user resumes interaction
- Only one generation request executes at a time (newer requests cancel older ones)
- Errors don't crash application (logged to stderr, old buffer retained)
- Thread-safe buffer transfer using proper Qt signal types

Testing Requirements:

- Integration test: Verify UI remains responsive during data generation (simulate slow provider)
- Thread safety test: Concurrent operations don't cause data races
- Cancellation test: Start generation, trigger cancellation, verify no completion signal
- Error handling test: Provider throws exception, verify error handling and logging
- Performance test: Verify minimal overhead for thread creation/destruction

Dependencies: DAR-4, DAR-11---

## DAR-13: Main Window and Layout

**Summary:** Implement main application window with OpenGL widget and layout**Description:**You need to create the main Qt window that hosts the OpenGL viewport and prepares for UI controls.Implementation Requirements:

- Create `MainWindow` class in `src/ui/main_window.h` and `src/ui/main_window.cpp`
- Inherit from `QMainWindow`
- Implement these components:
- Central widget layout containing `ViewportRenderer`
- Fixed window size based on `AppConfig` viewport dimensions (non-resizable)
- Menu bar or toolbar placeholder for future controls
- Status bar for messages/errors
- Update `src/main.cpp`:
- Create `QApplication` instance
- Load `AppConfig` with default values
- Create and show `MainWindow`
- Set up signal/slot connections between components:
    - DataRefreshManager → DataWorker (trigger refresh)
    - DataWorker → ViewportRenderer (update buffer)
- Instantiate all major components (ViewportRenderer, ViewportState, DataRefreshManager, DataWorker, MockDataProvider)
- Handle OpenGL init failures gracefully (print error and exit)
- Apply basic window styling (optional but recommended)

Acceptance Criteria:

- Application launches with fixed-size window (800x800 + chrome)
- OpenGL widget displays within window with correct dimensions
- Window title is set appropriately
- Non-resizable window constraint enforced
- Application exits cleanly (no crashes on close)
- Component connections established correctly

Testing Requirements:

- Manual functional testing: Launch application, verify window appears correctly
- Manual test: Close window, verify clean exit
- Integration test: Verify signal/slot connections work (mock signals)
- No crashes during startup or shutdown

Dependencies: DAR-5, DAR-6, DAR-11, DAR-12---

## DAR-14: UI Controls (Zoom, Reset, Coordinate Display)

**Summary:** Implement UI controls for zoom, reset, and coordinate information display**Description:**You need to add interactive UI controls that provide manual zoom control and viewport information display.Implementation Requirements:

- Add these controls to `MainWindow` layout:
- **Zoom Slider**: Horizontal slider for manual zoom in/out
    - Map slider position to log scale zoom levels
    - Update `ViewportState` when slider changes
    - Synchronize slider position when mouse wheel zoom occurs
- **Coordinate Display**: Read-only text fields showing current viewport bounds
    - Display: "X: [xMin, xMax]  Y: [yMin, yMax]"
    - Update in real-time during zoom/pan operations
    - Format numbers with appropriate precision (e.g., 3 decimal places)
- **Reset Button**: Button to return to default view
    - Call `ViewportState::reset()`
    - Trigger immediate data refresh with default bounds
    - Reset zoom slider position
- Position controls in toolbar or side panel (not overlaying viewport)
- Connect controls to appropriate signals:
- Slider value changed → update zoom
- Reset button clicked → reset state and request data
- ViewportState changed → update coordinate display
- Ensure controls don't block or slow down interaction

Acceptance Criteria:

- Zoom slider controls zoom level (synchronized with mouse wheel)
- Coordinate display updates in real-time during zoom/pan
- Reset button returns to default view (X[-2.0, 1.0], Y[-1.5, 1.5])
- All controls are visually clear and properly labeled
- UI layout is clean and doesn't overlap with viewport
- Controls respond immediately without lag

Testing Requirements:

- Manual functional testing: Exercise all controls, verify behavior
- Integration test: Verify zoom slider ↔ mouse wheel synchronization
- Integration test: Reset button restores exact default state
- Unit tests: Coordinate formatting (verify decimal precision)

Dependencies: DAR-8, DAR-9, DAR-10, DAR-13---

## DAR-15: Integration Testing and Performance Validation

**Summary:** Comprehensive integration testing and performance validation**Description:**You need to perform end-to-end integration testing and validate that all performance requirements are met.Implementation Requirements:

- Create integration test suite covering these scenarios:
- **Startup flow**: App launches → default data loads → displays correctly
- **Zoom interaction flow**: Scroll wheel → viewport updates → refresh triggers after delay → new data displays
- **Pan interaction flow**: Click-drag → viewport updates → refresh triggers after delay → new data displays
- **Combined interaction**: Rapid zoom+pan sequence → single refresh after stop
- **Reset flow**: Reset button → state reverts → refresh with default bounds
- **UI synchronization**: Controls reflect current state accurately
- **Error handling**: Simulate data provider failure, verify graceful handling
- Performance validation tests:
- Measure frame rate during zoom/pan operations (target: 60 FPS)
- Measure texture update time (target: <16ms for 800x800 buffer)
- Measure data generation time with mock provider (target: <5s for 800x800)
- Measure debounce timer accuracy (should match configured delay ±50ms)
- Memory leak detection: Run application through interaction cycles, monitor memory usage
- Create manual test plan document for QA
- Set up performance benchmarking code (can be conditional compilation or separate test executable)

Acceptance Criteria:

- All integration scenarios pass successfully
- Frame rate maintains 60 FPS during smooth zoom/pan operations
- Texture updates complete within frame budget (<16ms)
- Mock data generation completes in reasonable time (<5s)
- No memory leaks detected during extended testing
- Error handling scenarios don't crash application
- Performance metrics documented in test report

Testing Requirements:

- Full integration test coverage for all user workflows
- Performance benchmarks for rendering, texture updates, and data generation
- Memory leak detection (use valgrind or similar tools)
- Thread safety validation under load
- Error injection tests for all error paths

Dependencies: All previous tasks (DAR-1 through DAR-14)---

## Summary Dependency Graph

```mermaid
graph TD
    DAR1[DAR-1: Project Setup]
    DAR2[DAR-2: Config System]
    DAR3[DAR-3: PixelBuffer]
    DAR4[DAR-4: Data Provider]
    DAR5[DAR-5: OpenGL Widget]
    DAR6[DAR-6: Shader & Texture]
    DAR7[DAR-7: Coordinate Mapper]
    DAR8[DAR-8: Viewport State]
    DAR9[DAR-9: Zoom Interaction]
    DAR10[DAR-10: Pan Interaction]
    DAR11[DAR-11: Refresh Manager]
    DAR12[DAR-12: Worker Thread]
    DAR13[DAR-13: Main Window]
    DAR14[DAR-14: UI Controls]
    DAR15[DAR-15: Integration Testing]
    
    DAR1 --> DAR2
    DAR1 --> DAR3
    DAR3 --> DAR4
    DAR1 --> DAR5
    DAR5 --> DAR6
    DAR2 --> DAR7
    DAR6 --> DAR7
    DAR2 --> DAR8
    DAR7 --> DAR8
    DAR7 --> DAR9
    DAR8 --> DAR9
    DAR6 --> DAR9
    DAR7 --> DAR10
    DAR8 --> DAR10
    DAR6 --> DAR10
    DAR2 --> DAR11
    DAR8 --> DAR11
    DAR4 --> DAR12
    DAR11 --> DAR12
    DAR5 --> DAR13
    DAR6 --> DAR13
    DAR11 --> DAR13
    DAR12 --> DAR13
    DAR8 --> DAR14
    DAR9 --> DAR14
    DAR10 --> DAR14
    DAR13 --> DAR14
    DAR1 --> DAR15
    DAR2 --> DAR15
    DAR3 --> DAR15
    DAR4 --> DAR15
    DAR5 --> DAR15
    DAR6 --> DAR15
    DAR7 --> DAR15
    DAR8 --> DAR15
    DAR9 --> DAR15
    DAR10 --> DAR15
    DAR11 --> DAR15
    DAR12 --> DAR15
    DAR13 --> DAR15
    DAR14 --> DAR15
```



## Implementation Order Recommendation

Based on dependencies, the recommended implementation order is:**Sprint 1 (Foundation):**

1. DAR-1 (Project Setup)
2. DAR-2 (Config System)
3. DAR-3 (PixelBuffer)

**Sprint 2 (Rendering Core):**

4. DAR-4 (Data Provider)
5. DAR-5 (OpenGL Widget)
6. DAR-6 (Shader & Texture)

**Sprint 3 (Coordinate & State):**

7. DAR-7 (Coordinate Mapper)
8. DAR-8 (Viewport State)

**Sprint 4 (Interaction):**

9. DAR-9 (Zoom)
10. DAR-10 (Pan)
11. DAR-11 (Refresh Manager)

**Sprint 5 (Threading & UI):**

12. DAR-12 (Worker Thread)
13. DAR-13 (Main Window)
14. DAR-14 (UI Controls)

**Sprint 6 (Quality Assurance):**

15. DAR-15 (Integration Testing)

## Notes