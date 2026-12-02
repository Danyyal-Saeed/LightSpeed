#include <windows.h>

namespace Game {
    float paddleY = 0.0f;
    float rightPaddleY = 0.0f;

    float ClampPaddle(float y) {
        if (y > 0.8f) {
            return 0.8f;
        }

        if (y < -0.8f) {
            return -0.8f;
        }

        return y;
    }

    void Update(HWND window, float dt) {
        float leftDirection = 0.0f;
        float rightDirection = 0.0f;

        if (GetForegroundWindow() == window) {
            if (GetAsyncKeyState('W') < 0) {
                leftDirection += 1.0f;
            }

            if (GetAsyncKeyState('S') < 0) {
                leftDirection -= 1.0f;
            }

            if (GetAsyncKeyState(VK_UP) < 0) {
                rightDirection += 1.0f;
            }

            if (GetAsyncKeyState(VK_DOWN) < 0) {
                rightDirection -= 1.0f;
            }
        }

        paddleY = ClampPaddle(paddleY + leftDirection * 1.2f * dt);
        rightPaddleY = ClampPaddle(rightPaddleY + rightDirection * 1.2f * dt);
    }
}