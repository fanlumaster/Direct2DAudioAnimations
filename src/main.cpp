#define NOMINMAX
#include <windows.h>
#include <d2d1.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>

#pragma comment(lib, "d2d1")

namespace
{
constexpr UINT_PTR kTimerId = 1;
constexpr int kWindowWidth = 200;
constexpr int kWindowHeight = 60;
constexpr int kBarCount = 30;
constexpr float kDotRadius = 1.6f;
constexpr float kMaxHalfHeight = 27.0f;

ID2D1Factory *g_factory = nullptr;
ID2D1HwndRenderTarget *g_rt = nullptr;
ID2D1SolidColorBrush *g_barBrush = nullptr;
ID2D1SolidColorBrush *g_bgBrush = nullptr;
float g_levels[kBarCount] = {};
DWORD g_startTick = 0;
} // namespace

template <typename T> void SafeRelease(T **obj)
{
    if (*obj)
    {
        (*obj)->Release();
        *obj = nullptr;
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

bool InitD2D()
{
    return SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &g_factory));
}

bool EnsureRenderTarget(HWND hwnd)
{
    if (g_rt)
        return true;

    RECT rc{};
    GetClientRect(hwnd, &rc);
    D2D1_SIZE_U size = D2D1::SizeU(rc.right - rc.left, rc.bottom - rc.top);

    HRESULT hr = g_factory->CreateHwndRenderTarget(D2D1::RenderTargetProperties(), D2D1::HwndRenderTargetProperties(hwnd, size), &g_rt);
    if (FAILED(hr))
        return false;

    hr = g_rt->CreateSolidColorBrush(D2D1::ColorF(0.07f, 0.08f, 0.10f, 1.0f), &g_bgBrush);
    if (FAILED(hr))
        return false;

    hr = g_rt->CreateSolidColorBrush(D2D1::ColorF(0.20f, 0.95f, 0.55f, 1.0f), &g_barBrush);
    return SUCCEEDED(hr);
}

void UpdateWaveLevels()
{
    const float t = (GetTickCount() - g_startTick) / 1000.0f;
    const float speechGate = std::max(0.0f, std::sin(t * 2.2f));
    const float envelope = speechGate * speechGate;

    for (int i = 0; i < kBarCount; ++i)
    {
        const float phase = t * 8.0f + i * 0.37f;
        const float harmonic = std::fabs(std::sin(phase));
        const float jitter = static_cast<float>(std::rand() % 100) / 100.0f;
        const float rawTarget = envelope * (0.18f + 0.82f * harmonic) + envelope * 0.08f * jitter;
        const float target = std::max(0.0f, std::min(1.0f, rawTarget));
        g_levels[i] = g_levels[i] * 0.78f + target * 0.22f;
    }
}

void DrawWave(HWND hwnd)
{
    if (!EnsureRenderTarget(hwnd))
        return;

    RECT rc{};
    GetClientRect(hwnd, &rc);
    const float w = static_cast<float>(rc.right - rc.left);
    const float h = static_cast<float>(rc.bottom - rc.top);
    const float centerY = h * 0.5f;
    const float step = w / static_cast<float>(kBarCount);
    const float barWidth = std::max(2.0f, step * 0.45f);

    g_rt->BeginDraw();
    g_rt->FillRectangle(D2D1::RectF(0.0f, 0.0f, w, h), g_bgBrush);

    for (int i = 0; i < kBarCount; ++i)
    {
        const float x = (i + 0.5f) * step;
        const float half = kDotRadius + g_levels[i] * (kMaxHalfHeight - kDotRadius);
        if (g_levels[i] < 0.06f)
        {
            g_rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(x, centerY), kDotRadius, kDotRadius), g_barBrush);
        }
        else
        {
            const D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(
                D2D1::RectF(x - barWidth * 0.5f, centerY - half, x + barWidth * 0.5f, centerY + half),
                barWidth * 0.5f, barWidth * 0.5f);
            g_rt->FillRoundedRectangle(rr, g_barBrush);
        }
    }

    const HRESULT hr = g_rt->EndDraw();
    if (hr == D2DERR_RECREATE_TARGET)
    {
        SafeRelease(&g_barBrush);
        SafeRelease(&g_bgBrush);
        SafeRelease(&g_rt);
    }
}

HWND CreateWaveWindow(HINSTANCE hInstance)
{
    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hbrBackground = nullptr;
    wc.lpszClassName = L"D2DMicWaveWindow";

    if (!RegisterClassW(&wc))
        return nullptr;

    return CreateWindowExW(0, wc.lpszClassName, L"", WS_POPUP, 120, 120, kWindowWidth, kWindowHeight, nullptr, nullptr, hInstance, nullptr);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        g_startTick = GetTickCount();
        SetTimer(hwnd, kTimerId, 16, nullptr);
        return 0;

    case WM_TIMER:
        if (wParam == kTimerId)
        {
            UpdateWaveLevels();
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_SIZE:
        if (g_rt)
        {
            g_rt->Resize(D2D1::SizeU(LOWORD(lParam), HIWORD(lParam)));
        }
        return 0;

    case WM_PAINT:
    case WM_DISPLAYCHANGE: {
        PAINTSTRUCT ps{};
        BeginPaint(hwnd, &ps);
        DrawWave(hwnd);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        KillTimer(hwnd, kTimerId);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, message, wParam, lParam);
}

int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow)
{
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    if (!InitD2D())
        return -1;

    HWND hwnd = CreateWaveWindow(hInstance);
    if (!hwnd)
        return -1;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    SafeRelease(&g_barBrush);
    SafeRelease(&g_bgBrush);
    SafeRelease(&g_rt);
    SafeRelease(&g_factory);

    return static_cast<int>(msg.wParam);
}
