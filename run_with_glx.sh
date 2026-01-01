#!/bin/bash
# Force Qt to use GLX instead of EGL for OpenGL context creation
# This resolves "QEGLPlatformContext: Failed to create context" errors

cd "$(dirname "$0")/build/Debug"

echo "System OpenGL capabilities:"
glxinfo 2>/dev/null | grep "OpenGL core profile version" || echo "  glxinfo not available"

echo ""
echo "Starting application with GLX backend..."
echo ""

# Force Qt to use XCB platform with GLX
export QT_XCB_GL_INTEGRATION=xcb_glx
export QT_QPA_PLATFORM=xcb

# Alternative: Force software rendering if needed
# export LIBGL_ALWAYS_SOFTWARE=1

./dynamic_axis "$@"

