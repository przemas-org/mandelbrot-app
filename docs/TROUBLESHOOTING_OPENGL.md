# OpenGL Context Creation Troubleshooting

## Issue: "QEGLPlatformContext: Failed to create context: 3009"

### Problem Description
When running `./dynamic_axis`, you may see errors like:
```
QEGLPlatformContext: Failed to create context: 3009
QOpenGLWidget: Failed to create context
```

This occurs when Qt tries to use EGL (Embedded GL) instead of GLX (X11 GL) for context creation, even though your system supports OpenGL 3.3+ via GLX.

### System Information
Your system has: **OpenGL 4.6 Core Profile (NVIDIA 580.119.02)**  
✅ This is well above the required OpenGL 3.3+

### Solution 1: Use the Wrapper Script (Recommended)

```bash
./run_with_glx.sh
```

This script automatically sets the correct environment variables to force Qt to use GLX.

### Solution 2: Set Environment Variables Manually

```bash
cd build/Debug
export QT_XCB_GL_INTEGRATION=xcb_glx
export QT_QPA_PLATFORM=xcb
./dynamic_axis
```

### Solution 3: Always Use GLX (Persistent)

Add to your `~/.bashrc` or `~/.zshrc`:
```bash
export QT_XCB_GL_INTEGRATION=xcb_glx
export QT_QPA_PLATFORM=xcb
```

Then run:
```bash
source ~/.bashrc  # or ~/.zshrc
./dynamic_axis
```

## Verification

When running correctly, you should see:
```
Testing OpenGL context creation...
OpenGL context created successfully:
  Version: 3.3
  Profile: Core
OpenGL Version: 3.3
ViewportRenderer: OpenGL initialization successful
```

Then a window will appear with a dark gray background (800x800 pixels).

## Why This Happens

### EGL vs GLX
- **GLX**: Traditional X11 OpenGL integration (works on your system)
- **EGL**: Embedded/cross-platform OpenGL (used by Wayland, embedded systems)

Qt can be built with both EGL and GLX support. When both are available, Qt may prefer EGL by default, but your OpenGL drivers may only properly support GLX for desktop applications.

### Why EGL Fails Here
Error code 3009 (EGL_BAD_MATCH) typically means:
- The requested OpenGL version/profile doesn't match what's available via EGL
- EGL configuration doesn't support the requested surface format
- Your NVIDIA drivers prioritize GLX for desktop OpenGL

## Alternative: Software Rendering (Not Recommended)

If GLX still doesn't work, you can use software rendering:
```bash
export LIBGL_ALWAYS_SOFTWARE=1
./dynamic_axis
```

**Warning:** This will be very slow and defeat the purpose of GPU acceleration.

## System-Specific Notes

### NVIDIA Drivers
- Your system uses NVIDIA drivers (580.119.02)
- NVIDIA drivers have excellent GLX support
- GLX is the preferred backend for NVIDIA on X11

### Wayland Users
If you're running Wayland instead of X11:
1. Check your session: `echo $XDG_SESSION_TYPE`
2. If "wayland", you may need to:
   - Run under XWayland (automatic for Qt apps usually)
   - Or ensure EGL/Wayland support is properly configured

## Debugging Commands

### Check OpenGL Support
```bash
glxinfo | grep "OpenGL core profile version"
```
Expected: OpenGL core profile version string: 4.6.0 NVIDIA 580.119.02

### Check Display
```bash
echo $DISPLAY
```
Expected: :0 or :1 (some X display number)

### Check Session Type
```bash
echo $XDG_SESSION_TYPE
```
Expected: x11 (if running X11)

### Test OpenGL Rendering
```bash
glxgears
```
Should show rotating gears (tests basic GLX functionality)

## Qt Environment Variables Reference

| Variable | Value | Purpose |
|----------|-------|---------|
| `QT_XCB_GL_INTEGRATION` | `xcb_glx` | Force GLX backend for OpenGL |
| `QT_QPA_PLATFORM` | `xcb` | Use X11/XCB platform |
| `LIBGL_ALWAYS_SOFTWARE` | `1` | Force software rendering (slow) |
| `QT_DEBUG_PLUGINS` | `1` | Debug Qt plugin loading |
| `QSG_INFO` | `1` | Show Qt scene graph info |

## Updated Run Instructions

### Quick Start (Use This)
```bash
cd /home/przemas/proj/dynamic_axis_rendering
./run_with_glx.sh
```

### Manual Run
```bash
cd /home/przemas/proj/dynamic_axis_rendering/build/Debug
QT_XCB_GL_INTEGRATION=xcb_glx QT_QPA_PLATFORM=xcb ./dynamic_axis
```

## Summary

✅ **Your system fully supports OpenGL 3.3+ (you have 4.6!)**  
✅ **The application code is correct**  
✅ **Solution: Use GLX instead of EGL**  
✅ **Use the provided `run_with_glx.sh` script**

---

**Status:** Issue identified and resolved  
**Root Cause:** Qt using EGL instead of GLX  
**Solution:** Set `QT_XCB_GL_INTEGRATION=xcb_glx`

