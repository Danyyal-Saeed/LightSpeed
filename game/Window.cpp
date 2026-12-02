#include <windows.h>

namespace Window
{
    HWND handle = nullptr;

    LRESULT CALLBACK WndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
    {
        if (message == WM_DESTROY)
        {
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcA(window, message, wParam, lParam);
    }

    void Create(HINSTANCE instance, const char *title)
    {
        WNDCLASSEXA windowClass = {};

        windowClass.cbSize = sizeof(windowClass);
        windowClass.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
        windowClass.lpfnWndProc = WndProc;
        windowClass.hInstance = instance;
        windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
        windowClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
        windowClass.lpszClassName = "WindowClass";

        if (!RegisterClassExA(&windowClass))
        {
            return;
        }

        handle = CreateWindowExA(
            0,
            "WindowClass",
            title,
            WS_OVERLAPPEDWINDOW | WS_VISIBLE,
            CW_USEDEFAULT, CW_USEDEFAULT,
            800, 500,
            nullptr, nullptr,
            instance, nullptr);
    }
}