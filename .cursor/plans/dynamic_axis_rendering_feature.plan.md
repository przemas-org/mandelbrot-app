# Dynamic Axis Rendering Application - Feature Design

## 1. Summary

Create a Linux desktop application that renders RGB pixel buffers using OpenGL acceleration, supporting interactive zoom and pan operations. The application will dynamically request new pixel data when the user stops interacting with the viewport, passing current coordinate boundaries to a data provider callback.

## 2. Context

The project is a new C++ application built with:

- **Build System**: CMake with Conan package management
- **Framework**: Qt6 (OpenGLWidgets module)
- **Platform**: Linux only
- **Current State**: Minimal skeleton with Qt6 dependencies configured in [`CMakeLists.txt`](CMakeLists.txt)

The application targets use cases where pixel data represents computed visualizations (e.g., fractals, scientific simulations) that need different levels of detail at different zoom levels.

## 3. Functional Requirements

### 3.1 Pixel Buffer Rendering

- Display rectangular RGB pixel buffers (uint8_t components, 3 bytes per pixel)
- Default buffer size: 800x800 pixels (configurable)
- Map pixel buffer to 2D Cartesian coordinate system
- Default coordinate range: X[-2.0, 1.0], Y[-1.5, 1.5]
- Use bilinear interpolation when rendering scaled buffers

### 3.2 Interactive Zoom

- Support zoom range: 0.1x to 10000x magnification
- Discrete zoom levels with configurable step factor (default: 4x)
- Zoom centered on mouse cursor position
- Trigger: Mouse scroll wheel (up = zoom in, down = zoom out)
- Maintain coordinate mapping during zoom operations

### 3.3 Interactive Pan

- Click-and-drag panning with mouse
- Constrain panning to initial coordinate boundaries
- Smooth, responsive dragging without lag

### 3.4 Dynamic Data Refresh

- Detect when user stops zooming or panning
- Apply configurable delay (default: 1-2 seconds) before triggering refresh
- Cancel pending refresh if user resumes interaction
- Pass current viewport coordinate bounds (X_min, X_max, Y_min, Y_max) to data provider
- Replace entire pixel buffer with new data matching current viewport
- Maintain interpolated view of old data until new data arrives

### 3.5 User Interface Controls

- **Zoom Controls**: Slider for zoom in/out
- **Coordinate Display**: Real-time display of current viewport bounds (X_min, X_max, Y_min, Y_max)
- **Reset Button**: Return to default coordinate range and zoom level
- **Fixed Viewport Size**: Non-resizable window to ensure data dimensions always match

### 3.6 Data Provider Interface

- Synchronous callback function signature receiving viewport coordinates
- Execute on background thread to prevent UI blocking
- Mock implementation for initial development
- Error handling: Print errors to stderr without crashing

## 4. Non-functional Requirements

### 4.1 Performance

- Smooth interaction at 60 FPS during zoom/pan operations
- GPU-accelerated rendering using OpenGL shaders
- Efficient texture updates when new pixel data arrives
- Background thread execution for data generation to prevent UI freezing

### 4.2 Usability

- Intuitive mouse-based interaction model
- Immediate visual feedback during zoom/pan
- Clear coordinate information display
- Visual consistency during data transitions

### 4.3 Reliability

- Graceful error handling for OpenGL initialization failures (print error and exit)
- Graceful error handling for data provider failures (print error, keep old buffer)
- No crashes or undefined behavior during rapid interaction
- Thread-safe communication between UI and worker threads

### 4.4 Maintainability

- Configurable parameters (buffer size, zoom steps, delay, coordinate bounds)
- Clean separation between rendering, interaction, and data provision
- Extensible architecture for future data provider implementations

## 5. Proposed Design

### Architecture Overview

```mermaid
graph TB
    subgraph ui [User Interface Layer]
        MainWindow[Main Window]
        GLWidget[OpenGL Widget]
        Controls[UI Controls]
    end
    
    subgraph render [Rendering Layer]
        TextureMgr[Texture Manager]
        Shader[OpenGL Shader]
        ViewTransform[View Transform]
    end
    
    subgraph interaction [Interaction Layer]
        EventHandler[Event Handler]
        ViewportState[Viewport State]
        RefreshTimer[Refresh Timer]
    end
    
    subgraph data [Data Layer]
        DataProvider[Data Provider Interface]
        MockProvider[Mock Implementation]
        WorkerThread[Worker Thread]
    end
    
    MainWindow --> GLWidget
    MainWindow --> Controls
    GLWidget --> TextureMgr
    GLWidget --> Shader
    GLWidget --> ViewTransform
    GLWidget --> EventHandler
    EventHandler --> ViewportState
    EventHandler --> RefreshTimer
    RefreshTimer --> WorkerThread
    WorkerThread --> DataProvider
    DataProvider --> MockProvider
    WorkerThread --> TextureMgr
```



### Component Responsibilities

**Main Window**: Qt main window hosting OpenGL widget and UI controls, coordinating layout.**OpenGL Widget**: Custom QOpenGLWidget subclass managing OpenGL context, rendering loop, and input events.**Texture Manager**: Handles OpenGL texture creation, updates, and memory management for pixel buffers.**Shader**: GLSL shader program for textured quad rendering with transformation matrix.**View Transform**: Manages coordinate system transformations between screen pixels, viewport coordinates, and data space.**Event Handler**: Processes mouse events (scroll, click, drag) and translates to viewport operations.**Viewport State**: Maintains current zoom level, pan offset, and coordinate bounds.**Refresh Timer**: Debouncing timer that triggers data refresh after interaction stops.**Worker Thread**: Background thread executing data provider callback without blocking UI.**Data Provider Interface**: Abstract interface for pixel data generation callbacks.**Mock Provider**: Temporary implementation generating test patterns based on coordinates.

## 6. System Components

### 6.1 Core Classes

**ViewportRenderer** (QOpenGLWidget subclass)

- Initializes OpenGL resources
- Renders textured quad with current pixel buffer
- Handles paint events and OpenGL state management

**ViewportController**

- Processes mouse input events
- Updates viewport state
- Manages interaction state machine (idle, zooming, panning)

**CoordinateMapper**

- Converts between screen pixels and world coordinates
- Calculates zoom factors and transformations
- Validates coordinate boundaries

**PixelBuffer**

- Encapsulates RGB pixel data vector
- Provides dimensions and data access
- Thread-safe data replacement

**DataRefreshManager**

- Manages debounce timer
- Coordinates worker thread execution
- Handles request cancellation

**IDataProvider** (abstract interface)

- Pure virtual method for pixel generation
- Input: viewport bounds (X_min, X_max, Y_min, Y_max, width, height)
- Output: PixelBuffer or error status

**MockDataProvider** (IDataProvider implementation)

- Generates test patterns (gradients, checkerboards, coordinate-based colors)
- Simulates processing delay

### 6.2 Configuration Structure

```cpp
struct AppConfig {
    // Viewport settings
    int viewportWidth = 800;
    int viewportHeight = 800;
    
    // Coordinate system
    double initialXMin = -2.0;
    double initialXMax = 1.0;
    double initialYMin = -1.5;
    double initialYMax = 1.5;
    
    // Zoom settings
    double zoomStepFactor = 4.0;
    double minZoomLevel = 0.1;
    double maxZoomLevel = 10000.0;
    
    // Refresh settings
    int refreshDelayMs = 1500;
};
```



## 7. Sequence Diagrams

### 7.1 Application Startup

```mermaid
sequenceDiagram
    participant Main
    participant Window as Main Window
    participant GL as OpenGL Widget
    participant Config
    participant Provider as Data Provider
    
    Main->>Config: Load configuration
    Main->>Window: Create window
    Window->>GL: Create OpenGL widget
    GL->>GL: Initialize OpenGL context
    alt OpenGL init success
        GL->>Provider: Request initial data
        Provider->>GL: Return default buffer
        GL->>GL: Create texture
        Window->>Window: Show window
    else OpenGL init failure
        GL->>Main: Report error
        Main->>Main: "Print error and exit"
    end
```



### 7.2 Zoom Interaction Flow

```mermaid
sequenceDiagram
    participant User
    participant Widget as OpenGL Widget
    participant Controller as Viewport Controller
    participant State as Viewport State
    participant Timer as Refresh Timer
    participant Worker as Worker Thread
    participant Provider as Data Provider
    
    User->>Widget: Scroll mouse wheel
    Widget->>Controller: Handle scroll event
    Controller->>State: Calculate new zoom at cursor
    Controller->>Timer: Reset timer
    Controller->>Widget: Trigger repaint
    Widget->>Widget: "Render with interpolation"
    
    Note over Timer: Wait for delay period
    
    User->>Widget: Scroll again
    Widget->>Controller: Handle scroll event
    Controller->>Timer: "Cancel and reset"
    
    Note over Timer: Wait for delay period
    Note over User: User stops scrolling
    
    Timer->>Worker: Trigger refresh
    Worker->>State: Get current bounds
    Worker->>Provider: "Request data(bounds)"
    Provider->>Worker: Return new pixel buffer
    Worker->>Widget: "Update texture(buffer)"
    Widget->>Widget: Trigger repaint
```



### 7.3 Pan Interaction Flow

```mermaid
sequenceDiagram
    participant User
    participant Widget as OpenGL Widget
    participant Controller as Viewport Controller
    participant State as Viewport State
    participant Timer as Refresh Timer
    
    User->>Widget: Mouse press
    Widget->>Controller: Handle press event
    Controller->>State: "Set state: panning"
    
    loop While dragging
        User->>Widget: Mouse move
        Widget->>Controller: Handle move event
        Controller->>State: Update pan offset
        Controller->>Timer: Reset timer
        Controller->>Widget: Trigger repaint
    end
    
    User->>Widget: Mouse release
    Widget->>Controller: Handle release event
    Controller->>State: "Set state: idle"
    
    Note over Timer: Wait for delay period
    Timer->>Timer: "Trigger refresh(as in zoom flow)"
```



## 8. Data Model Changes

### Current State

- Minimal application skeleton with no data structures

### New Data Structures

**PixelBuffer Data Structure**

- Vector of uint8_t storing RGB triplets
- Dimensions (width, height)
- Timestamp for version tracking

**ViewportState Data Structure**

- Current world coordinate bounds (X_min, X_max, Y_min, Y_max)
- Zoom level multiplier
- Pan offset in world coordinates
- Interaction state flag (idle, zooming, panning)

**TextureResources**

- OpenGL texture ID
- Texture dimensions
- Pixel format information

## 9. Affected Services / Modules

### New Modules to Create

- **Rendering Module**: OpenGL widget, shader management, texture handling
- **Interaction Module**: Event handlers, viewport controller, state management
- **Data Module**: Provider interface, mock implementation, worker thread
- **Configuration Module**: Settings loader and validator
- **UI Module**: Main window, control widgets, coordinate display

### Modified Files

- [`src/main.cpp`](src/main.cpp): Initialize Qt application, create main window
- [`CMakeLists.txt`](CMakeLists.txt): Add Qt Widgets and OpenGL dependencies
- [`conanfile.py`](conanfile.py): May need additional dependencies for threading

### Dependencies

- Qt6 Core (application framework)
- Qt6 Widgets (UI controls)
- Qt6 OpenGLWidgets (rendering surface)
- Qt6 OpenGL (OpenGL integration)
- Standard C++ threading library

## 10. Risks and Alternatives

### Risk: UI Thread Blocking During Data Generation

**Mitigation**: Use Qt worker thread (QThread) with signal/slot communication for thread-safe buffer updates.**Alternative**: Use async data provider with futures/promises, but adds complexity.

### Risk: Large Pixel Buffers Causing Memory Issues

**Mitigation**: Impose reasonable maximum buffer size (e.g., 8192x8192), validate allocations.**Alternative**: Implement tile-based rendering for very large datasets (future enhancement).

### Risk: OpenGL Version Compatibility on Linux

**Mitigation**: Target OpenGL 3.3 Core Profile (widely supported), check version at runtime.**Alternative**: Fallback to software rendering (not recommended due to performance).

### Risk: Rapid Zoom/Pan Causing Request Queue Buildup

**Mitigation**: Cancel pending requests immediately when new interaction starts, only one request in flight.**Alternative**: Queue management system (over-engineered for current requirements).

### Risk: Coordinate Precision Loss at Extreme Zoom

**Mitigation**: Use double precision for all coordinate calculations, validate bounds.**Alternative**: Switch to arbitrary precision library (overkill for 10000x max zoom).

## 11. Open Questions

None - all clarifying questions have been answered by the user in the requirements gathering phase.---

## Implementation Phases

This feature will be implemented in the following phases:**Phase 1: Core Rendering Infrastructure**

- Set up Qt application structure with QMainWindow
- Implement basic QOpenGLWidget subclass
- Create simple shader for textured quad rendering
- Render static test pixel buffer

**Phase 2: Coordinate System and Transformations**

- Implement coordinate mapper with Cartesian space
- Add viewport state management
- Integrate transformation matrix into shader
- Validate coordinate boundary constraints

**Phase 3: Zoom Interaction**

- Implement mouse wheel event handling
- Add discrete zoom level calculations
- Implement zoom centered on cursor position
- Add bilinear interpolation for scaled rendering

**Phase 4: Pan Interaction**

- Implement mouse drag event handling
- Add pan offset calculations with boundary constraints
- Integrate pan into view transformation

**Phase 5: Dynamic Data Refresh**

- Create data provider interface
- Implement mock data provider with test patterns
- Add debounce timer for interaction stop detection
- Implement request cancellation logic

**Phase 6: Background Processing**

- Create worker thread infrastructure
- Implement thread-safe buffer exchange
- Add signal/slot communication for data updates
- Test UI responsiveness during data generation

**Phase 7: UI Controls**

- Add zoom control buttons/slider
- Implement coordinate display widget
- Add reset to default button