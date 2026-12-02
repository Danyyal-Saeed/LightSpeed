#include <windows.h>
#include <GL/gl.h>

namespace Graphics {
    HDC deviceContext = nullptr;
    HGLRC renderingContext = nullptr;

    bool Create(HWND window) {
        deviceContext = GetDC(window);

        if (deviceContext == nullptr) {
            return false;
        }

        PIXELFORMATDESCRIPTOR format = {};
        format.nSize = sizeof(format);
        format.nVersion = 1;
        format.dwFlags = PFD_DRAW_TO_WINDOW |
                         PFD_SUPPORT_OPENGL |
                         PFD_DOUBLEBUFFER;
        format.iPixelType = PFD_TYPE_RGBA;
        format.cColorBits = 32;

        int selectedFormat = ChoosePixelFormat(deviceContext, &format);

        if (selectedFormat == 0) {
            return false;
        }

        if (!SetPixelFormat(deviceContext, selectedFormat, &format)) {
            return false;
        }

        renderingContext = wglCreateContext(deviceContext);

        if (renderingContext == nullptr) {
            return false;
        }

        return wglMakeCurrent(deviceContext, renderingContext) != FALSE;
    }

    void Draw(HWND window, float paddleY, float rightPaddleY) {
        RECT area = {};
        GetClientRect(window, &area);

        glViewport(0, 0, area.right, area.bottom);

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glColor3f(1.0f, 1.0f, 1.0f);
        glRectf(-0.9f, paddleY - 0.2f, -0.85f, paddleY + 0.2f);
        glRectf(0.85f, rightPaddleY - 0.2f, 0.9f, rightPaddleY + 0.2f);

        SwapBuffers(deviceContext);
    }
}