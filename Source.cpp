#pragma comment(linker, "/SUBSYSTEM:WINDOWS")
#pragma comment(linker, "/ENTRY:WinMainCRTStartup")

#include <windows.h>
#include <d2d1.h>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "user32.lib")

// Define CrosshairStyle first
struct CrosshairStyle {
    std::string name;
    D2D1_COLOR_F color;
    float thickness;
    float size;
    float gap;
    bool hasDot;
    float dotSize;
};

class CrosshairOverlay {
private:
    HWND hwnd;
    ID2D1Factory* d2dFactory;
    ID2D1HwndRenderTarget* renderTarget;
    ID2D1SolidColorBrush* brush;
    ID2D1StrokeStyle* strokeStyle;
    CrosshairStyle currentCrosshair;
    HHOOK keyboardHook;
    std::vector<CrosshairStyle> crosshairs;
    bool shouldClose;

public:
    CrosshairOverlay() : hwnd(nullptr), d2dFactory(nullptr), renderTarget(nullptr),
        brush(nullptr), strokeStyle(nullptr), keyboardHook(nullptr),
        shouldClose(false) {
        InitCrosshairs();
        GetRandomCrosshair();
    }

    void InitCrosshairs() {
        crosshairs = {
            // Good crosshairs
            {"Pro Green", D2D1::ColorF(0, 1, 0), 1.0f, 12.0f, -2.0f, false, 0},
            {"Precision Cyan", D2D1::ColorF(0, 1, 1), 1.0f, 8.0f, -1.0f, true, 2.0f},
            {"S1mple Style", D2D1::ColorF(1, 1, 0), 1.5f, 10.0f, -2.0f, true, 1.5f},
            {"ZywOo Special", D2D1::ColorF(0, 0.5f, 1), 1.0f, 6.0f, -3.0f, false, 0},
            {"GOD Tier", D2D1::ColorF(1, 0, 0), 1.0f, 14.0f, -1.0f, true, 2.0f},
            {"Bad Troll", D2D1::ColorF(1, 1, 1), 8.0f, 40.0f, 20.0f, false, 0},
            {"Blind Mode", D2D1::ColorF(0, 0, 0), 15.0f, 30.0f, 30.0f, true, 15.0f},
            {"Crayon Mess", D2D1::ColorF(1, 0.5f, 0.8f), 10.0f, 50.0f, 25.0f, true, 10.0f},
            {"CHAOS", D2D1::ColorF(1, 0, 1), 5.0f, 25.0f, 10.0f, true, 8.0f},
        };
    }

    void GetRandomCrosshair() {
        int index = rand() % crosshairs.size();
        currentCrosshair = crosshairs[index];

        // Force redraw
        InvalidateRect(hwnd, nullptr, TRUE);

        // Flash window to show key was detected
        FlashWindow(hwnd, TRUE);
    }

    // Global keyboard hook
    static LRESULT CALLBACK KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
        if (nCode == HC_ACTION && wParam == WM_KEYDOWN) {
            KBDLLHOOKSTRUCT* kbd = (KBDLLHOOKSTRUCT*)lParam;

            // Get the instance from window property
            CrosshairOverlay* pThis = (CrosshairOverlay*)GetProp(GetDesktopWindow(), L"OverlayInstance");

            if (kbd->vkCode == 0xBA) { // ; key
                if (pThis) {
                    pThis->GetRandomCrosshair();
                }
                return 1; // Block the key
            }
            else if (kbd->vkCode == VK_ESCAPE) {
                if (pThis) {
                    pThis->shouldClose = true;
                    PostQuitMessage(0);
                }
                return 1;
            }
        }
        return CallNextHookEx(NULL, nCode, wParam, lParam);
    }

    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        CrosshairOverlay* pThis = reinterpret_cast<CrosshairOverlay*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));

        switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            BeginPaint(hwnd, &ps);
            if (pThis && pThis->renderTarget) {
                pThis->OnPaint();
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }

    void OnPaint() {
        if (!renderTarget) return;

        renderTarget->BeginDraw();
        renderTarget->Clear(D2D1::ColorF(0, 0, 0, 0));

        RECT rect;
        GetClientRect(hwnd, &rect);
        float centerX = (rect.left + rect.right) / 2.0f;
        float centerY = (rect.top + rect.bottom) / 2.0f;

        brush->SetColor(currentCrosshair.color);
        DrawSingleCrosshair(centerX, centerY, currentCrosshair);

        renderTarget->EndDraw();
    }

    void DrawSingleCrosshair(float x, float y, CrosshairStyle& ch) {
        float size = ch.size;
        float thickness = ch.thickness;
        float gap = ch.gap;

        // Top
        renderTarget->DrawLine(
            D2D1::Point2F(x, y - gap),
            D2D1::Point2F(x, y - gap - size),
            brush, thickness, strokeStyle
        );

        // Bottom
        renderTarget->DrawLine(
            D2D1::Point2F(x, y + gap),
            D2D1::Point2F(x, y + gap + size),
            brush, thickness, strokeStyle
        );

        // Left
        renderTarget->DrawLine(
            D2D1::Point2F(x - gap, y),
            D2D1::Point2F(x - gap - size, y),
            brush, thickness, strokeStyle
        );

        // Right
        renderTarget->DrawLine(
            D2D1::Point2F(x + gap, y),
            D2D1::Point2F(x + gap + size, y),
            brush, thickness, strokeStyle
        );

        // Dot
        if (ch.hasDot) {
            renderTarget->FillEllipse(
                D2D1::Ellipse(D2D1::Point2F(x, y), ch.dotSize, ch.dotSize),
                brush
            );
        }
    }

    bool Initialize(HINSTANCE hInstance) {
        // Register window class
        WNDCLASSEX wc = {};
        wc.cbSize = sizeof(WNDCLASSEX);
        wc.lpfnWndProc = WindowProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = L"CrosshairOverlay";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

        RegisterClassEx(&wc);

        // Create fullscreen transparent window
        int screenWidth = GetSystemMetrics(SM_CXSCREEN);
        int screenHeight = GetSystemMetrics(SM_CYSCREEN);

        hwnd = CreateWindowEx(
            WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
            L"CrosshairOverlay",
            L"CS2 Crosshair",
            WS_POPUP,
            0, 0, screenWidth, screenHeight,
            nullptr, nullptr, hInstance, nullptr
        );

        if (!hwnd) return false;

        // Make black transparent
        SetLayeredWindowAttributes(hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)this);

        // Initialize Direct2D
        D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &d2dFactory);

        d2dFactory->CreateStrokeStyle(
            D2D1::StrokeStyleProperties(
                D2D1_CAP_STYLE_ROUND,
                D2D1_CAP_STYLE_ROUND,
                D2D1_CAP_STYLE_ROUND,
                D2D1_LINE_JOIN_ROUND,
                10.0f
            ),
            nullptr, 0,
            &strokeStyle
        );

        RECT rc;
        GetClientRect(hwnd, &rc);
        d2dFactory->CreateHwndRenderTarget(
            D2D1::RenderTargetProperties(
                D2D1_RENDER_TARGET_TYPE_DEFAULT,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)
            ),
            D2D1::HwndRenderTargetProperties(hwnd, D2D1::SizeU(rc.right - rc.left, rc.bottom - rc.top)),
            &renderTarget
        );

        renderTarget->CreateSolidColorBrush(D2D1::ColorF(0, 1, 0, 1), &brush);

        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);

        // Install keyboard hook
        keyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, KeyboardProc, GetModuleHandle(NULL), 0);

        // Store instance for hook
        SetProp(GetDesktopWindow(), L"OverlayInstance", (HANDLE)this);

        return true;
    }

    void Run() {
        MSG msg;
        while (!shouldClose && GetMessage(&msg, nullptr, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    ~CrosshairOverlay() {
        if (keyboardHook) UnhookWindowsHookEx(keyboardHook);
        RemoveProp(GetDesktopWindow(), L"OverlayInstance");
        if (strokeStyle) strokeStyle->Release();
        if (brush) brush->Release();
        if (renderTarget) renderTarget->Release();
        if (d2dFactory) d2dFactory->Release();
        if (hwnd) DestroyWindow(hwnd);
    }
};

// Use WinMain as entry point
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    srand(time(nullptr));

    // Show a message box that the app is running
    MessageBox(NULL, L"CS2 Crosshair Gambler is running!\n\nPress ; to change crosshair\nPress ESC to exit",
        L"Crosshair Gambler", MB_OK | MB_ICONINFORMATION);

    CrosshairOverlay overlay;
    if (!overlay.Initialize(hInstance)) {
        MessageBox(NULL, L"Failed to initialize overlay!", L"Error", MB_OK);
        return 1;
    }

    overlay.Run();

    return 0;
}