#define NOMINMAX
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <string>
#include <cmath>
#include <windows.h>
#include <GL/gl.h>

namespace Window {
    HWND handle = nullptr;

    LRESULT CALLBACK WndProc(HWND window, UINT message,
                             WPARAM w, LPARAM l) {
        if (message == WM_CLOSE || message == WM_DESTROY) {
            PostQuitMessage(0);
            return 0;
        }

        return DefWindowProcA(window, message, w, l);
    }

    bool Create() {
        HINSTANCE instance = GetModuleHandleA(nullptr);

        WNDCLASSEXA wc = {};
        wc.cbSize = sizeof(wc);
        wc.style = CS_OWNDC;
        wc.lpfnWndProc = WndProc;
        wc.hInstance = instance;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = "LightSpeedWindow";

        if (!RegisterClassExA(&wc)) return false;

        RECT size = {0, 0, 800, 500};
        AdjustWindowRect(&size, WS_OVERLAPPEDWINDOW, FALSE);

        handle = CreateWindowExA(
            0, wc.lpszClassName, "LightSpeed Pong",
            WS_OVERLAPPEDWINDOW | WS_VISIBLE,
            CW_USEDEFAULT, CW_USEDEFAULT,
            size.right - size.left, size.bottom - size.top,
            nullptr, nullptr, instance, nullptr
        );

        return handle != nullptr;
    }
}

namespace Graphics {
    HDC dc = nullptr;
    HGLRC context = nullptr;

    bool Create(HWND window) {
        dc = GetDC(window);
        if (!dc) return false;

        PIXELFORMATDESCRIPTOR p = {};
        p.nSize = sizeof(p);
        p.nVersion = 1;
        p.dwFlags = PFD_DRAW_TO_WINDOW |
                    PFD_SUPPORT_OPENGL |
                    PFD_DOUBLEBUFFER;
        p.iPixelType = PFD_TYPE_RGBA;
        p.cColorBits = 32;

        int format = ChoosePixelFormat(dc, &p);

        if (!format || !SetPixelFormat(dc, format, &p)) {
            return false;
        }

        context = wglCreateContext(dc);

        return context && wglMakeCurrent(dc, context);
    }

    void Draw(HWND window, float left, float right,
              float x, float y) {
        RECT area = {};
        GetClientRect(window, &area);

        if (!area.right || !area.bottom) return;

        int width = area.right;
        int height = width * 5 / 8;

        if (height > area.bottom) {
            height = area.bottom;
            width = height * 8 / 5;
        }

        glViewport(
            (area.right - width) / 2,
            (area.bottom - height) / 2,
            width, height
        );

        glClearColor(0.025f, 0.035f, 0.055f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glColor3f(0.25f, 0.3f, 0.4f);

        for (float line = -1.0f; line < 1.0f; line += 0.13f) {
            glRectf(-0.004f, line, 0.004f, line + 0.06f);
        }

        glColor3f(1, 1, 1);

        glRectf(-0.9f, left - 0.2f, -0.85f, left + 0.2f);
        glRectf(0.85f, right - 0.2f, 0.9f, right + 0.2f);
        glRectf(x - 0.016f, y - 0.025f,
                x + 0.016f, y + 0.025f);

        SwapBuffers(dc);
    }

    void Close(HWND window) {
        wglMakeCurrent(nullptr, nullptr);

        if (context) wglDeleteContext(context);
        if (dc) ReleaseDC(window, dc);
    }
}

namespace Game {
    float left = 0, right = 0, x = 0, y = 0;
    float speed = 0.6f, vx = 0.6f, vy = 0.24f;

    int leftScore = 0;
    int rightScore = 0;

    bool moving = true;

    float Clamp(float value, float low, float high) {
        if (value < low) return low;
        if (value > high) return high;
        return value;
    }

    void Serve(bool toRight) {
        x = y = 0;
        vx = toRight ? speed : -speed;
        vy = speed * 0.4f;
    }

    void SetRate(int rate) {
        speed = Clamp(0.6f * rate / 1000.0f, 0.12f, 0.7f);
        Serve(true);
    }

    void Bounce(float paddle, bool toRight) {
        vx = toRight ? speed : -speed;
        vy = Clamp((y - paddle) * speed / 0.2f, -speed, speed);

        if (std::fabs(vy) < speed * 0.1f) {
            vy = speed * 0.1f;
        }
    }

    void Update(HWND window, float dt, char role, bool linked) {
        if (GetForegroundWindow() == window) {
            float direction =
                (GetAsyncKeyState('W') < 0 ? 1.0f : 0.0f) -
                (GetAsyncKeyState('S') < 0 ? 1.0f : 0.0f);

            if (role == 'B') {
                right = Clamp(right + direction * 1.2f * dt,
                              -0.8f, 0.8f);
            } else {
                left = Clamp(left + direction * 1.2f * dt,
                             -0.8f, 0.8f);
            }

            if (role == 'L') {
                float arrows =
                    (GetAsyncKeyState(VK_UP) < 0 ? 1.0f : 0.0f) -
                    (GetAsyncKeyState(VK_DOWN) < 0 ? 1.0f : 0.0f);

                right = Clamp(right + arrows * 1.2f * dt,
                              -0.8f, 0.8f);
            }

            if (role != 'B' && GetAsyncKeyState('R') < 0) {
                leftScore = rightScore = 0;
                Serve(true);
            }
        }

        if (!linked || !moving ||
            leftScore >= 9 || rightScore >= 9) {
            return;
        }

        float oldX = x;

        x += vx * dt;
        y += vy * dt;

        if (y > 0.975f) {
            y = 1.95f - y;
            vy = -std::fabs(vy);
        }

        if (y < -0.975f) {
            y = -1.95f - y;
            vy = std::fabs(vy);
        }

        if (role == 'B') {
            x = Clamp(x, -0.984f, 0.984f);
            return;
        }

        if (vx < 0 &&
            oldX - 0.016f >= -0.85f &&
            x - 0.016f <= -0.85f &&
            std::fabs(y - left) <= 0.225f) {

            x = -0.834f;
            Bounce(left, true);
        }

        if (vx > 0 &&
            oldX + 0.016f <= 0.85f &&
            x + 0.016f >= 0.85f &&
            std::fabs(y - right) <= 0.225f) {

            x = 0.834f;
            Bounce(right, false);
        }

        if (x < -1.016f) {
            ++rightScore;
            Serve(true);
        }

        if (x > 1.016f) {
            ++leftScore;
            Serve(false);
        }
    }

    uint8_t Pack(float value) {
        return uint8_t(
            (Clamp(value, -1, 1) + 1) * 127.5f + 0.5f
        );
    }

    float Unpack(int value) {
        return value / 127.5f - 1.0f;
    }

    void Encode(uint8_t data[5], char role, bool linked) {
        if (role == 'B') {
            data[0] = Pack(right);

            for (int i = 1; i < 5; ++i) {
                data[i] = 0;
            }

            return;
        }

        data[0] = Pack(x);
        data[1] = Pack(y);
        data[2] = Pack(left);
        data[3] = uint8_t(leftScore | (rightScore << 4));

        int vertical = int(
            Clamp(vy / speed, -1, 1) * 31 + 31.5f
        );

        data[4] = uint8_t(
            vertical |
            (vx > 0 ? 64 : 0) |
            (linked && leftScore < 9 && rightScore < 9 ? 128 : 0)
        );
    }

    void Decode(const unsigned data[5], char role) {
        if (role == 'A') {
            right = Clamp(Unpack(data[0]), -0.8f, 0.8f);
            return;
        }

        x = Unpack(data[0]);
        y = Unpack(data[1]);
        left = Clamp(Unpack(data[2]), -0.8f, 0.8f);

        leftScore = data[3] & 15;
        rightScore = (data[3] >> 4) & 15;

        vx = (data[4] & 64) ? speed : -speed;
        vy = (int(data[4] & 63) - 31) * speed / 31.0f;
        moving = (data[4] & 128) != 0;
    }
}

namespace SerialPort {
    HANDLE handle = INVALID_HANDLE_VALUE;
    std::string pending;

    void Close() {
        if (handle != INVALID_HANDLE_VALUE) {
            CloseHandle(handle);
        }

        handle = INVALID_HANDLE_VALUE;
    }

    bool Open(const char* port) {
        std::string name = "\\\\.\\" + std::string(port);

        handle = CreateFileA(
            name.c_str(), GENERIC_READ | GENERIC_WRITE,
            0, nullptr, OPEN_EXISTING, 0, nullptr
        );

        if (handle == INVALID_HANDLE_VALUE) return false;

        DCB dcb = {};
        dcb.DCBlength = sizeof(dcb);

        if (!GetCommState(handle, &dcb)) {
            Close();
            return false;
        }

        dcb.BaudRate = 115200;
        dcb.ByteSize = 8;
        dcb.Parity = NOPARITY;
        dcb.StopBits = ONESTOPBIT;
        dcb.fBinary = TRUE;

        dcb.fParity = FALSE;
        dcb.fOutxCtsFlow = FALSE;
        dcb.fOutxDsrFlow = FALSE;
        dcb.fDsrSensitivity = FALSE;
        dcb.fOutX = FALSE;
        dcb.fInX = FALSE;
        dcb.fDtrControl = DTR_CONTROL_DISABLE;
        dcb.fRtsControl = RTS_CONTROL_DISABLE;
        dcb.fAbortOnError = FALSE;

        COMMTIMEOUTS times = {};
        times.ReadIntervalTimeout = MAXDWORD;
        times.WriteTotalTimeoutConstant = 20;

        if (!SetCommState(handle, &dcb) ||
            !SetCommTimeouts(handle, &times)) {
            Close();
            return false;
        }

        SetupComm(handle, 4096, 4096);
        Sleep(1500);
        PurgeComm(handle, PURGE_RXCLEAR | PURGE_TXCLEAR);

        return true;
    }

    bool Send(const std::string& text) {
        DWORD written = 0;

        return WriteFile(
            handle, text.data(), DWORD(text.size()),
            &written, nullptr
        ) && written == text.size();
    }

    bool ReadLine(std::string& line) {
        if (pending.find('\n') == std::string::npos) {
            char buffer[512];
            DWORD count = 0;

            if (!ReadFile(handle, buffer, sizeof(buffer),
                          &count, nullptr)) {
                return false;
            }

            pending.append(buffer, count);

            if (pending.size() > 4096) {
                pending.clear();
            }
        }

        size_t end = pending.find('\n');

        if (end == std::string::npos) return false;

        line = pending.substr(0, end);
        pending.erase(0, end + 1);

        return true;
    }
}

struct Stats {
    unsigned sent = 0;
    unsigned received = 0;
    unsigned bad = 0;
    unsigned average = 0;
    unsigned minimum = 0;
    unsigned maximum = 0;
    unsigned elapsed = 0;
};

int main(int argc, char** argv) {
    char role = argc > 1
        ? char(std::toupper((unsigned char)argv[1][0]))
        : 'L';

    int rate = argc > 3 ? std::atoi(argv[3]) : 1000;

    bool test = argc > 4 &&
                std::string(argv[4]) == "test";

    int seconds = argc > 5 ? std::atoi(argv[5]) : 60;

    if ((role != 'L' && role != 'A' && role != 'B') ||
        (role != 'L' && argc < 3) ||
        (rate != 100 && rate != 250 && rate != 500 &&
         rate != 1000 && rate != 2000) ||
        (test && role == 'L') ||
        seconds < 10 || seconds > 3600) {

        std::puts(
            "Local: Pong.exe\n"
            "Link: Pong.exe A COM6 1000\n"
            "Test: Pong.exe A COM6 1000 test 60"
        );

        return 1;
    }

    if (role != 'L' && !SerialPort::Open(argv[2])) {
        std::printf(
            "Cannot open %s. Close its serial monitor "
            "and check the COM number.\n", argv[2]
        );

        return 1;
    }

    if (!test &&
        (!Window::Create() ||
         !Graphics::Create(Window::handle))) {

        MessageBoxA(nullptr, "Window/OpenGL setup failed.",
                    "LightSpeed", MB_OK);

        SerialPort::Close();
        return 1;
    }

    Game::SetRate(role == 'L' ? 1000 : rate);

    Stats stats;

    bool ready = role == 'L';
    bool running = true;

    double lastReceive = -100;
    double lastConfig = -10;
    double lastData = -10;
    double lastTitle = -10;
    double lastPrint = -10;
    double started = -1;

    unsigned pattern = 0;

    auto beginning = std::chrono::steady_clock::now();
    auto previous = beginning;

    double now = 0;

    while (running) {
        auto current = std::chrono::steady_clock::now();

        now = std::chrono::duration<double>(
            current - beginning
        ).count();

        float dt = std::chrono::duration<float>(
            current - previous
        ).count();

        previous = current;

        if (dt > 0.05f) dt = 0.05f;

        MSG message = {};

        while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) running = false;

            TranslateMessage(&message);
            DispatchMessageA(&message);
        }

        if (!running) break;

        if (role != 'L') {
            std::string line;

            while (SerialPort::ReadLine(line)) {
                char board = 0;
                unsigned boardRate = 0;
                unsigned sequence = 0;
                unsigned data[5] = {};

                if (std::sscanf(
                        line.c_str(), "READY %c %u",
                        &board, &boardRate) == 2 &&
                    board == role &&
                    boardRate == unsigned(rate)) {

                    if (!ready) {
                        ready = true;
                        started = now;
                        std::puts("ESP32 ready.");
                    }
                }

                if (std::sscanf(
                        line.c_str(), "R %u %u %u %u %u %u",
                        &sequence, &data[0], &data[1],
                        &data[2], &data[3], &data[4]) == 6) {

                    bool valid = sequence < 256;

                    for (unsigned value : data) {
                        if (value > 255) valid = false;
                    }

                    if (valid && ready) {
                        lastReceive = now;

                        if (!test) {
                            Game::Decode(data, role);
                        }
                    }
                }

                Stats update;

                if (std::sscanf(
                        line.c_str(),
                        "STAT %u %u %u %u %u %u %u",
                        &update.sent, &update.received,
                        &update.bad, &update.average,
                        &update.minimum, &update.maximum,
                        &update.elapsed) == 7 &&
                    update.received <= update.sent) {

                    stats = update;
                }
            }

            if (!ready && now - lastConfig >= 3) {
                char command[64];

                std::snprintf(
                    command, sizeof(command),
                    "C %c %d %d\n", role, rate, test ? 1 : 0
                );

                if (!SerialPort::Send(command)) {
                    std::puts("Serial write failed.");
                    break;
                }

                lastConfig = now;
            }

            if (!ready && now > 12) {
                std::puts(
                    "No firmware reply. Upload the new ESP32 code."
                );
                break;
            }
        }

        bool linked = role == 'L' ||
            (ready && now - lastReceive < 1.0 + 600.0 / rate);

        if (!test) {
            Game::Update(Window::handle, dt, role, linked);
        }

        if (role != 'L' && ready && now - lastData >= 0.1) {
            uint8_t data[5];

            if (test) {
                for (int i = 0; i < 5; ++i) {
                    data[i] = uint8_t(pattern * 17 + i * 43);
                }

                ++pattern;

            } else {
                Game::Encode(data, role, linked);
            }

            char command[96];

            std::snprintf(
                command, sizeof(command),
                "D %u %u %u %u %u\n",
                unsigned(data[0]), unsigned(data[1]),
                unsigned(data[2]), unsigned(data[3]),
                unsigned(data[4])
            );

            if (!SerialPort::Send(command)) {
                std::puts("Serial write failed.");
                break;
            }

            lastData = now;
        }

        double failed = stats.sent
            ? 100.0 * (stats.sent - stats.received) / stats.sent
            : 0;

        if (test && role == 'A' && now - lastPrint >= 1) {
            if (stats.received) {
                std::printf(
                    "sent=%u returned=%u failed=%.1f%% "
                    "mean_RTT=%.2f_ms\n",
                    stats.sent, stats.received,
                    failed, stats.average / 1000.0
                );
            } else {
                std::printf(
                    "sent=%u returned=0 | "
                    "waiting for a valid round trip\n",
                    stats.sent
                );
            }

            lastPrint = now;
        }

        if (test && role == 'A' &&
            ready && now - started >= seconds) {
            break;
        }

        if (!test) {
            if (now - lastTitle >= 0.5) {
                char title[256];

                if (role == 'A' && stats.received) {
                    std::snprintf(
                        title, sizeof(title),
                        "LightSpeed | %d : %d | A | %s | "
                        "RTT %.1f ms | failed %.1f%% | W/S | R reset",
                        Game::leftScore, Game::rightScore,
                        linked ? "LINK OK" : "WAITING FOR LINK",
                        stats.average / 1000.0, failed
                    );

                } else {
                    std::snprintf(
                        title, sizeof(title),
                        "LightSpeed | %d : %d | %s | %s | %s",
                        Game::leftScore, Game::rightScore,
                        role == 'L' ? "LOCAL" :
                            (role == 'A' ? "A" : "B"),
                        linked ? "PLAY" : "WAITING FOR LINK",
                        role == 'L' ? "W/S + arrows | R reset" :
                            (role == 'A' ? "W/S | R reset" : "W/S")
                    );
                }

                SetWindowTextA(Window::handle, title);
                lastTitle = now;
            }

            Graphics::Draw(
                Window::handle, Game::left,
                Game::right, Game::x, Game::y
            );
        }

        Sleep(test ? 2 : 1);
    }

    if (role == 'A' && stats.sent) {
        double elapsed = stats.elapsed / 1000.0;

        double failed =
            100.0 * (stats.sent - stats.received) / stats.sent;

        double payload = elapsed > 0
            ? stats.received * 5.0 / elapsed
            : 0;

        std::ofstream csv("results.csv", std::ios::app);

        if (!csv) {
            std::puts(
                "Could not write results.csv in the current folder."
            );

        } else {
            if (csv.tellp() == 0) {
                csv << "mode,bit_rate,sent,returned,failed_percent,"
                       "mean_RTT_ms,min_RTT_ms,max_RTT_ms,"
                       "forward_payload_Bps,seconds\n";
            }

            csv << (test ? "test" : "game") << ','
                << rate << ','
                << stats.sent << ','
                << stats.received << ','
                << failed << ',';

            if (stats.received) {
                csv << stats.average / 1000.0 << ','
                    << stats.minimum / 1000.0 << ','
                    << stats.maximum / 1000.0;
            } else {
                csv << ",,";
            }

            csv << ',' << payload << ',' << elapsed << '\n';

            std::printf(
                "Saved results.csv: %u/%u successful round trips; "
                "%.2f%% failed; %.2f payload B/s.\n",
                stats.received, stats.sent, failed, payload
            );
        }

        if (!stats.received) {
            std::puts("NO LINK: latency was not measured.");
        }
    }

    if (role != 'L') {
        SerialPort::Send("X\n");
        Sleep(30);
        SerialPort::Close();
    }

    if (!test) {
        Graphics::Close(Window::handle);
        DestroyWindow(Window::handle);
    }

    return 0;
}