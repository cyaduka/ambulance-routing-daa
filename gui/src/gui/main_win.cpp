// main_win.cpp - the Windows part: create the window, run the frame loop,
// pass mouse and keys to the app, and copy each finished frame to the screen.
//
//   AmbulanceGUI.exe                         normal window
//   AmbulanceGUI.exe --shot <scene> <file>   draw one scene to a PNG and exit
//                                            (used to make the screenshots)
#include <windows.h>
#include <commdlg.h>
#include <gdiplus.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <string>

#include "app.h"
#include "canvas.h"
#include "draw.h"

namespace {

const float DESIGN_H = 900, MIN_W = 1280;

App g_app;
Canvas g_canvas;
Input g_in;
HWND g_wnd = nullptr;
HDC g_memDC = nullptr;
HBITMAP g_bmp = nullptr;
void* g_bits = nullptr;
int g_w = 0, g_h = 0;  // client size in physical pixels

// Logical canvas: always 900 "pixels" tall (at least 1280 wide), scaled to the window.
float scaleFor(int w, int h) {
    float s = h / DESIGN_H;
    if (w / s < MIN_W) s = w / MIN_W;
    return s > 0.2f ? s : 0.2f;
}

void makeBackBuffer(int w, int h) {
    if (g_memDC) {
        DeleteObject(g_bmp);
        DeleteDC(g_memDC);
    }
    g_w = w > 1 ? w : 1;
    g_h = h > 1 ? h : 1;
    HDC screen = GetDC(nullptr);
    g_memDC = CreateCompatibleDC(screen);
    ReleaseDC(nullptr, screen);
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = g_w;
    bi.bmiHeader.biHeight = -g_h;  // top-down rows
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    g_bmp = CreateDIBSection(g_memDC, &bi, DIB_RGB_COLORS, &g_bits, nullptr, 0);
    SelectObject(g_memDC, g_bmp);
}

// Draws the app into the back buffer.
void render() {
    float s = scaleFor(g_w, g_h);
    Input in = g_in;
    in.mx /= s;
    in.my /= s;
    if (g_in.mx < 0) in.mx = in.my = -1;
    g_canvas.begin(g_memDC, s);
    drawFrame(g_app, g_canvas, in, g_w / s, g_h / s);
    g_canvas.end();
}

// Picks the UI font: Segoe UI on Windows; fallbacks for other systems (Wine).
bool fontExists(const wchar_t* name) {
    HDC dc = GetDC(nullptr);
    LOGFONTW lf = {};
    lf.lfCharSet = DEFAULT_CHARSET;
    wcsncpy(lf.lfFaceName, name, LF_FACESIZE - 1);
    bool found = false;
    EnumFontFamiliesExW(
        dc, &lf, [](const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM p) -> int { *(bool*)p = true; return 0; },
        (LPARAM)&found, 0);
    ReleaseDC(nullptr, dc);
    return found;
}

void chooseFonts() {
    for (const wchar_t* f : {L"Segoe UI", L"Inter", L"Arial"})
        if (fontExists(f)) {
            g_canvas.face = f;
            break;
        }
    for (const wchar_t* f : {L"Consolas", L"JetBrains Mono", L"Courier New"})
        if (fontExists(f)) {
            g_canvas.mono = f;
            break;
        }
}

// Run from the folder of the .exe so "data/..." is found even after a double-click.
void goToExeFolder() {
    char path[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string p(path, n);
    size_t slash = p.find_last_of("\\/");
    if (slash == std::string::npos) return;
    std::string dir = p.substr(0, slash);
    std::string probe = dir + "\\data\\scenarios\\dehradun_city.txt";
    if (GetFileAttributesA(probe.c_str()) != INVALID_FILE_ATTRIBUTES) SetCurrentDirectoryA(dir.c_str());
}

void startApp() {
    if (!loadScenario(g_app, "data/scenarios/dehradun_city.txt", 0)) newRandomCity(g_app);
    g_app.toastT = 0;
}

void onKey(WPARAM k) {
    if (k >= '1' && k <= '4') g_app.tab = (int)(k - '1');
    if (k == VK_SPACE && g_app.tab == TAB_DISPATCH) {
        Phase p = g_app.d.phase;
        if (p == SEARCH || p == CHOOSE || p == DRIVE) skipPhase(g_app);
        else startDispatch(g_app);
    }
    if (k == 'R') newRandomCity(g_app);
}

LRESULT CALLBACK wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_SIZE:
            makeBackBuffer(LOWORD(lp), HIWORD(lp));
            return 0;
        case WM_MOUSEMOVE:
            g_in.mx = (float)(short)LOWORD(lp);
            g_in.my = (float)(short)HIWORD(lp);
            {
                TRACKMOUSEEVENT t = {sizeof(t), TME_LEAVE, h, 0};
                TrackMouseEvent(&t);
            }
            return 0;
        case WM_MOUSELEAVE:
            g_in.mx = g_in.my = -1;
            return 0;
        case WM_LBUTTONDOWN:
            g_in.down = g_in.clicked = true;
            SetCapture(h);
            return 0;
        case WM_LBUTTONUP:
            g_in.down = false;
            ReleaseCapture();
            return 0;
        case WM_RBUTTONDOWN:
            g_in.rclicked = true;
            return 0;
        case WM_KEYDOWN:
            onKey(wp);
            return 0;
        case WM_SETCURSOR:
            if (LOWORD(lp) == HTCLIENT) {
                SetCursor(LoadCursor(nullptr, g_app.wantHand ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(h, &ps);
            BitBlt(dc, 0, 0, g_w, g_h, g_memDC, 0, 0, SRCCOPY);
            EndPaint(h, &ps);
            return 0;
        }
        case WM_GETMINMAXINFO: {
            MINMAXINFO* mm = (MINMAXINFO*)lp;
            mm->ptMinTrackSize.x = 960;
            mm->ptMinTrackSize.y = 640;
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

int encoderClsid(const WCHAR* mime, CLSID* clsid) {
    UINT n = 0, size = 0;
    Gdiplus::GetImageEncodersSize(&n, &size);
    if (size == 0) return -1;
    Gdiplus::ImageCodecInfo* info = (Gdiplus::ImageCodecInfo*)malloc(size);
    Gdiplus::GetImageEncoders(n, size, info);
    for (UINT i = 0; i < n; i++)
        if (wcscmp(info[i].MimeType, mime) == 0) {
            *clsid = info[i].Clsid;
            free(info);
            return (int)i;
        }
    free(info);
    return -1;
}

// Advances the app by `seconds` in small steps, as if the window were running.
void simulate(float seconds) {
    for (float t = 0; t < seconds; t += 1.0f / 60) {
        update(g_app, 1.0f / 60);
        render();  // buttons are evaluated while drawing; mouse is off-screen
    }
}

void waitForWorkers() {
    while (g_app.r.running || g_app.r.scaling) Sleep(20);
    simulate(0.05f);
}

// Screenshot scenes for the documentation.
int shot(const std::string& scene, const std::string& file, int w, int h) {
    makeBackBuffer(w, h);
    g_in.mx = g_in.my = -1;
    startApp();
    if (scene == "dispatch_search") {
        setIncident(g_app, 3);
        startDispatch(g_app);
        simulate(g_app.d.stepDur * 9.5f);
    } else if (scene == "dispatch_drive") {
        setIncident(g_app, 3);
        g_app.d.showTable = true;
        startDispatch(g_app);
        skipPhase(g_app);
        simulate(0.1f);
        skipPhase(g_app);
        simulate(0.1f);
        simulate(g_app.d.driveDur * 0.42f);
    } else if (scene == "dispatch_arrived") {
        setIncident(g_app, 9);
        startDispatch(g_app);
        for (int i = 0; i < 3; i++) skipPhase(g_app), simulate(0.05f);
        simulate(0.6f);
    } else if (scene == "capacity_shock") {
        loadScenario(g_app, "data/scenarios/capacity_shock.txt", 1);
        g_app.toastT = 0;
        g_app.d.showTable = true;
        startDispatch(g_app);
        skipPhase(g_app);
        simulate(0.1f);
        simulate(0.9f);
    } else if (scene == "random_city") {
        g_app.randomSeed = 99;
        newRandomCity(g_app);
        g_app.toastT = 0;
        g_app.d.algo = 0;
        startDispatch(g_app);
        skipPhase(g_app);
        simulate(0.1f);
        skipPhase(g_app);
        simulate(0.1f);
        simulate(g_app.d.driveDur * 0.55f);
    } else if (scene == "allocation") {
        g_app.tab = TAB_ALLOC;
        simulate(3.0f);
    } else if (scene == "race") {
        g_app.tab = TAB_RACE;
        g_app.r.V = 600;
        startScaling(g_app);
        waitForWorkers();
        startRace(g_app);
        waitForWorkers();
        simulate(1.3f);
    } else if (scene == "how") {
        g_app.tab = TAB_HOW;
        simulate(0.1f);
    } else if (scene == "bad_file") {
        loadScenario(g_app, "data/scenarios/bad_city_example.txt", 3);
        simulate(0.2f);
    } else {
        fprintf(stderr, "unknown scene %s\n", scene.c_str());
        return 1;
    }
    render();
    Gdiplus::Bitmap bmp(g_w, g_h, g_w * 4, PixelFormat32bppRGB, (BYTE*)g_bits);
    CLSID png;
    encoderClsid(L"image/png", &png);
    std::wstring wf(file.begin(), file.end());
    return bmp.Save(wf.c_str(), &png, nullptr) == Gdiplus::Ok ? 0 : 2;
}

}  // namespace

bool openFileDialog(std::string& path) {
    char buf[MAX_PATH] = "";
    OPENFILENAMEA ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_wnd;
    ofn.lpstrFilter = "City files (*.txt)\0*.txt\0All files\0*.*\0";
    ofn.lpstrFile = buf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrInitialDir = "data\\scenarios";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    g_in.down = false;
    if (!GetOpenFileNameA(&ofn)) return false;
    path = buf;
    return true;
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int show) {
    SetProcessDPIAware();  // sharp text on high-DPI laptops
    Gdiplus::GdiplusStartupInput gsi;
    ULONG_PTR token;
    Gdiplus::GdiplusStartup(&token, &gsi, nullptr);
    goToExeFolder();
    chooseFonts();

    if (__argc >= 4 && std::string(__argv[1]) == "--shot") {
        int w = __argc >= 6 ? atoi(__argv[4]) : 1600, h = __argc >= 6 ? atoi(__argv[5]) : 900;
        int rc = shot(__argv[2], __argv[3], w, h);
        Gdiplus::GdiplusShutdown(token);
        return rc;
    }

    WNDCLASSW wc = {};
    wc.lpfnWndProc = wndProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.lpszClassName = L"AmbulanceGUI";
    RegisterClassW(&wc);

    // About 90% of the screen, keeping a 16:10-ish shape.
    RECT work;
    SystemParametersInfo(SPI_GETWORKAREA, 0, &work, 0);
    int sw = work.right - work.left, sh = work.bottom - work.top;
    int ch = std::min(sh * 92 / 100, 1000), cw = std::min(sw * 94 / 100, ch * 16 / 10 + 120);
    RECT r = {0, 0, cw, ch};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    int ww = r.right - r.left, wh = r.bottom - r.top;
    g_wnd = CreateWindowW(L"AmbulanceGUI", L"Smart Ambulance Dispatch  –  CSEG3053 DAA Project 01",
                          WS_OVERLAPPEDWINDOW, work.left + (sw - ww) / 2, work.top + (sh - wh) / 2, ww, wh, nullptr,
                          nullptr, inst, nullptr);
    startApp();
    ShowWindow(g_wnd, show);

    // Frame loop: handle every waiting message, update, draw, show. ~60 fps.
    using Clock = std::chrono::steady_clock;
    auto last = Clock::now();
    MSG m;
    bool running = true;
    while (running) {
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) running = false;
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        if (!running) break;
        auto now = Clock::now();
        float dt = std::chrono::duration<float>(now - last).count();
        last = now;
        if (dt > 0.1f) dt = 0.1f;
        update(g_app, dt);
        render();
        g_in.clicked = g_in.rclicked = false;  // a click counts for one frame only
        HDC dc = GetDC(g_wnd);
        BitBlt(dc, 0, 0, g_w, g_h, g_memDC, 0, 0, SRCCOPY);
        ReleaseDC(g_wnd, dc);
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 12, QS_ALLINPUT);
    }
    Gdiplus::GdiplusShutdown(token);
    return 0;
}
