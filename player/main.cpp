// SPDX-License-Identifier: GPL-2.0-or-later
// Win32 and WGL setup adapted from the Flower restoration.
#include "redline.h"
#include "launcher.h"
#include <sstream>

#include <windows.h>
#include <objbase.h>
#include <mmsystem.h>
#include <gl/GL.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
static bool done, paused, screenshot;
static Clock::time_point start, stopped;
static bool missing_device;
static constexpr auto title = L"Red Line by Condense & Mandarine (2003)";

static void toggle_pause(HWND hwnd) {
    paused = !paused;
    pause_music(paused);
    if (paused) stopped = Clock::now();
    else start += Clock::now() - stopped;
    SetWindowTextW(hwnd, paused ? L"Red Line by Condense & Mandarine (2003)  -  Pause" :
        missing_device ? L"Red Line by Condense & Mandarine (2003)  -  No audio device" : title);
}

static LRESULT CALLBACK window(HWND hwnd, UINT msg, WPARAM key, LPARAM info) {
    switch (msg) {
    case WM_CLOSE:
        done = true;
        return 0;
    case WM_KEYDOWN:
        if (key == VK_ESCAPE) done = true;
        if (key == VK_SPACE && !(info & (1L << 30))) toggle_pause(hwnd);
        if (key == 'S' && !(info & (1L << 30))) screenshot = true;
        return 0;
    case WM_ERASEBKGND:
        return 1;
    default:
        return DefWindowProcW(hwnd, msg, key, info);
    }
}

static void render(HWND hwnd, double frame) {
    RECT area{};
    GetClientRect(hwnd, &area);
    int scale = std::min(area.right / 16, area.bottom / 9);
    glViewport((area.right - scale * 16) / 2, (area.bottom - scale * 9) / 2,
               scale * 16, scale * 9);
    draw_show(frame);
}

// Capture the active viewport, excluding any letterboxing. Never overwrite.
static bool capture(unsigned frame) {
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    int width = viewport[2], height = viewport[3];
    if (!width || !height) return false;
    std::vector<unsigned char> pixels(width * height * 3);
    glReadPixels(viewport[0], viewport[1], width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    if (glGetError() != GL_NO_ERROR) return false;
    char name[64];
    sprintf_s(name, "redline-%04u.ppm", frame);
    FILE *out;
    if (fopen_s(&out, name, "wbx")) return false;
    fprintf(out, "P6\n%d %d\n255\n", width, height);
    for (int y = height - 1; y >= 0; --y)
        fwrite(pixels.data() + y * width * 3, 3, width, out);
    bool failed = ferror(out) != 0;
    return fclose(out) == 0 && !failed;
}

static int play(HWND hwnd, HDC dc, bool test, bool mute, int show,
                const std::vector<unsigned>& frames) {
    if (!load_show()) return 3;
    if (!mute && !decode_music()) return 4;
    if (test) {
        for (auto frame : frames) {
            render(hwnd, frame);
            if (!capture(frame)) return 5;
        }
        if (frames.empty()) {
            for (unsigned frame = 0; frame < frame_count; ++frame)
                render(hwnd, frame);
            glFinish();
            if (glGetError() != GL_NO_ERROR) return 6;
        }
        return 0;
    }
    close_setup();
    ShowWindow(hwnd, show);
    render(hwnd, 0);
    SwapBuffers(dc);

    missing_device = !mute && !start_music();
    if (missing_device) SetWindowTextW(hwnd, L"Red Line by Condense & Mandarine (2003)  -  No audio device");
    bool fine_timer = timeBeginPeriod(1) == TIMERR_NOERROR;
    start = Clock::now();
    while (!done) {
        auto frame = Clock::now();
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        auto elapsed = (paused ? stopped : Clock::now()) - start;
        double position = std::chrono::duration<double>(elapsed).count() * fps;
        if (position >= frame_count || done) break;
        if (!IsIconic(hwnd)) {
            render(hwnd, position);
            if (screenshot) {
                if (!capture(static_cast<unsigned>(position)))
                    SetWindowTextW(hwnd, L"Red Line  -  Could not create screenshot");
                screenshot = false;
            }
            SwapBuffers(dc);
        }
        auto wait = frame + (paused || IsIconic(hwnd) ? 40ms : 16ms) - Clock::now();
        if (wait > 0ms)
            MsgWaitForMultipleObjects(0, nullptr, FALSE,
                static_cast<DWORD>(std::chrono::duration_cast<std::chrono::milliseconds>(wait).count()), QS_ALLINPUT);
    }
    if (fine_timer) timeEndPeriod(1);
    return 0;
}

int WINAPI wWinMain(HINSTANCE app, HINSTANCE, PWSTR args, int show) {
    std::wistringstream options(args);
    std::wstring option;
    bool test = false, mute = false, launcher = false, fullscreen = false;
    std::vector<unsigned> frames;
    while (options >> option) {
        if (option == L"--mute") mute = true;
        else if (option == L"--setup") launcher = true;
        else if (option == L"--fullscreen") fullscreen = true;
        else if (option == L"--test") test = true;
        else if (option == L"--frame") {
            unsigned frame;
            if (!(options >> frame) || frame >= frame_count) return 7;
            frames.push_back(frame);
            test = mute = true;
        } else return 7;
    }
    SetProcessDPIAware();
    if (!test && launcher && !setup(fullscreen)) return 0;
    if (test) fullscreen = false;
    WNDCLASSW cls{};
    cls.hInstance = app;
    cls.lpszClassName = L"RedLine";
    cls.style = CS_OWNDC;
    cls.lpfnWndProc = window;
    cls.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    cls.hIcon = LoadIconW(app, MAKEINTRESOURCEW(IDI_REDLINE));
    if (!RegisterClassW(&cls)) return 1;
    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int w = work.right - work.left, h = work.bottom - work.top;
    int scale = test ? 40 : std::min({(w - 64) / 16, (h - 96) / 9, 80});
    RECT rect{0, 0, scale * 16, scale * 9};
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
    int dw = rect.right - rect.left, dh = rect.bottom - rect.top;
    int x = work.left + (w - dw) / 2, y = work.top + (h - dh) / 2;
    if (fullscreen) {
        x = y = 0;
        dw = GetSystemMetrics(SM_CXSCREEN);
        dh = GetSystemMetrics(SM_CYSCREEN);
    }
    HWND hwnd = CreateWindowW(cls.lpszClassName, title, fullscreen ? WS_POPUP : WS_OVERLAPPEDWINDOW,
        x, y, dw, dh, nullptr, nullptr, app, nullptr);
    if (!hwnd) return 1;
    HDC dc = GetDC(hwnd);
    PIXELFORMATDESCRIPTOR pfd{};
    pfd.nSize = sizeof pfd;
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    int format = ChoosePixelFormat(dc, &pfd);
    HGLRC gl = format && SetPixelFormat(dc, format, &pfd) ? wglCreateContext(dc) : nullptr;
    int result = 2;
    if (gl && wglMakeCurrent(dc, gl)) {
        if (SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {
            result = play(hwnd, dc, test, mute, show, frames);
            close_music();
            close_show();
            CoUninitialize();
        }
        wglMakeCurrent(nullptr, nullptr);
    }
    if (gl) wglDeleteContext(gl);
    ReleaseDC(hwnd, dc);
    DestroyWindow(hwnd);
    close_setup();
    if (result && !test) {
        const wchar_t *errors[] = {L"", L"", L"Cannot initialize OpenGL or COM.",
            L"Could not load the LightWave scenes.", L"Cannot decode the MP3. Try RedLine.exe --mute."};
        MessageBoxW(nullptr, errors[result], title, MB_ICONERROR);
    }
    return result;
}
