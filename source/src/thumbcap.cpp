// ui2: takes the editor's card pictures - one frame of the game's own window, cropped to a square around the copy and
// written as a small PNG. Windows.Graphics.Capture on the game's HWND first: it sees the game's picture only, so
// Modmee's own windows (panel, body, dots) are never in it. If that cannot start (an old Windows, a refused capture), a
// grab of the screen with Modmee's windows hidden from capture (WDA_EXCLUDEFROMCAPTURE) for that one grab.
// Its own translation unit: the C++/WinRT headers stay out of plugin.cpp's unity build.
// All work runs on one worker thread; the game thread only asks (tc_ask) and looks at the answer (tc_poll). Nothing
// here touches the game: no natives, no game memory - pixels of a window only.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <dwmapi.h>
#include <wincodec.h>
#include <unknwn.h>
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "windowsapp.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "ole32.lib")

#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif

namespace {
namespace wgc = winrt::Windows::Graphics::Capture;
namespace wdx = winrt::Windows::Graphics::DirectX;
namespace wd3 = winrt::Windows::Graphics::DirectX::Direct3D11;

struct Ask {
    uint32_t id = 0;
    HWND hwnd = nullptr;
    float cx = 0.5f, cy = 0.5f, half = 0.25f;  // the square: centre in the client area (0..1 of its width / height), half side (of its height)
    int out = 128;                             // the PNG's side in pixels
    std::wstring path;
};
struct Answer {
    int st = 0;  // 0 waiting, 1 written, -1 not
    std::string why;
};
std::mutex g_mx;
std::condition_variable g_cv;
std::deque<Ask> g_q;
std::unordered_map<uint32_t, Answer> g_ans;
std::thread g_th;
bool g_quit = false;
uint32_t g_next = 0;
int g_way = 0;  // 0 not tried yet, 1 WGC works, 2 WGC refused: screen grab

// ---- the picture: a crop of BGRA rows, area-averaged to out x out, written through WIC (.tmp, then moved in place)
bool write_png(const std::wstring& path, const std::vector<uint8_t>& px, int side, std::string& why)
{
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
    const std::wstring tmp = path + L".tmp";
    IWICImagingFactory* f = nullptr;
    IWICStream* st = nullptr;
    IWICBitmapEncoder* enc = nullptr;
    IWICBitmapFrameEncode* fr = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f));
    if (SUCCEEDED(hr))
        hr = f->CreateStream(&st);
    if (SUCCEEDED(hr))
        hr = st->InitializeFromFilename(tmp.c_str(), GENERIC_WRITE);
    if (SUCCEEDED(hr))
        hr = f->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc);
    if (SUCCEEDED(hr))
        hr = enc->Initialize(st, WICBitmapEncoderNoCache);
    if (SUCCEEDED(hr))
        hr = enc->CreateNewFrame(&fr, nullptr);
    if (SUCCEEDED(hr))
        hr = fr->Initialize(nullptr);
    if (SUCCEEDED(hr))
        hr = fr->SetSize(side, side);
    WICPixelFormatGUID fmt = GUID_WICPixelFormat32bppBGRA;
    if (SUCCEEDED(hr))
        hr = fr->SetPixelFormat(&fmt);
    if (SUCCEEDED(hr) && fmt != GUID_WICPixelFormat32bppBGRA)
        hr = E_FAIL;
    if (SUCCEEDED(hr))
        hr = fr->WritePixels(side, side * 4, static_cast<UINT>(px.size()), const_cast<BYTE*>(px.data()));
    if (SUCCEEDED(hr))
        hr = fr->Commit();
    if (SUCCEEDED(hr))
        hr = enc->Commit();
    if (fr)
        fr->Release();
    if (enc)
        enc->Release();
    if (st)
        st->Release();
    if (f)
        f->Release();
    if (FAILED(hr)) {
        DeleteFileW(tmp.c_str());
        char b[64];
        snprintf(b, sizeof b, "the PNG could not be written (0x%08lx)", static_cast<unsigned long>(hr));
        why = b;
        return false;
    }
    if (!MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(tmp.c_str());
        why = "the PNG could not be moved in place";
        return false;
    }
    return true;
}
// src: BGRA rows (pitch bytes apart) of the crop, w x h; out: side x side, opaque
bool shrink(const uint8_t* src, int pitch, int w, int h, int side, std::vector<uint8_t>& out, std::string& why)
{
    out.assign(static_cast<size_t>(side) * side * 4, 0);
    double sum = 0;
    for (int y = 0; y < side; ++y) {
        const int y0 = y * h / side, y1 = std::max(y0 + 1, (y + 1) * h / side);
        for (int x = 0; x < side; ++x) {
            const int x0 = x * w / side, x1 = std::max(x0 + 1, (x + 1) * w / side);
            uint32_t b = 0, g = 0, r = 0, n = 0;
            for (int yy = y0; yy < y1 && yy < h; ++yy) {
                const uint8_t* p = src + static_cast<size_t>(yy) * pitch + static_cast<size_t>(x0) * 4;
                for (int xx = x0; xx < x1 && xx < w; ++xx, p += 4)
                    b += p[0], g += p[1], r += p[2], ++n;
            }
            uint8_t* o = &out[(static_cast<size_t>(y) * side + x) * 4];
            if (n)
                o[0] = static_cast<uint8_t>(b / n), o[1] = static_cast<uint8_t>(g / n), o[2] = static_cast<uint8_t>(r / n);
            o[3] = 255;
            sum += o[0] + o[1] + o[2];
        }
    }
    if (sum / (3.0 * side * side) < 3.0) {  // a black frame (minimised, a loading screen, a refused grab): no picture is better
        why = "the frame was black";
        return false;
    }
    return true;
}
// the square in client pixels, kept inside the client area
bool crop_rect(const Ask& a, int cw, int ch, RECT& r)
{
    if (cw < 16 || ch < 16)
        return false;
    int half = static_cast<int>(a.half * ch);
    half = std::clamp(half, 8, std::min(cw, ch) / 2);
    int cx = static_cast<int>(a.cx * cw), cy = static_cast<int>(a.cy * ch);
    cx = std::clamp(cx, half, cw - half);
    cy = std::clamp(cy, half, ch - half);
    r = {cx - half, cy - half, cx + half, cy + half};
    return true;
}

// ---- Windows.Graphics.Capture: one session per picture, stopped right after (no capture runs between pictures)
struct Wgc {
    winrt::com_ptr<ID3D11Device> dev;
    winrt::com_ptr<ID3D11DeviceContext> ctx;
    wd3::IDirect3DDevice rtdev{nullptr};
    bool init(std::string& why)
    {
        if (dev)
            return true;
        D3D_FEATURE_LEVEL fl{};
        HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, dev.put(), &fl, ctx.put());
        if (FAILED(hr)) {
            char b[64];
            snprintf(b, sizeof b, "no D3D11 device (0x%08lx)", static_cast<unsigned long>(hr));
            why = b;
            dev = nullptr, ctx = nullptr;
            return false;
        }
        winrt::com_ptr<IDXGIDevice> dx = dev.as<IDXGIDevice>();
        winrt::com_ptr<IInspectable> insp;
        hr = CreateDirect3D11DeviceFromDXGIDevice(dx.get(), insp.put());
        if (FAILED(hr)) {
            why = "no WinRT device";
            dev = nullptr, ctx = nullptr;
            return false;
        }
        rtdev = insp.as<wd3::IDirect3DDevice>();
        return true;
    }
    bool grab(const Ask& a, std::vector<uint8_t>& px, std::string& why)
    {
        if (!wgc::GraphicsCaptureSession::IsSupported()) {
            why = "Windows.Graphics.Capture is not supported here";
            return false;
        }
        if (!init(why))
            return false;
        auto interop = winrt::get_activation_factory<wgc::GraphicsCaptureItem, IGraphicsCaptureItemInterop>();
        wgc::GraphicsCaptureItem item{nullptr};
        HRESULT hr = interop->CreateForWindow(a.hwnd, winrt::guid_of<wgc::GraphicsCaptureItem>(), winrt::put_abi(item));
        if (FAILED(hr) || !item) {
            char b[64];
            snprintf(b, sizeof b, "the game window could not be captured (0x%08lx)", static_cast<unsigned long>(hr));
            why = b;
            return false;
        }
        const auto size = item.Size();
        auto pool = wgc::Direct3D11CaptureFramePool::CreateFreeThreaded(rtdev, wdx::DirectXPixelFormat::B8G8R8A8UIntNormalized, 2, size);
        auto session = pool.CreateCaptureSession(item);
        try {
            session.IsCursorCaptureEnabled(false);
        } catch (...) {
        }
        try {
            session.IsBorderRequired(false);  // Windows 11: no yellow frame round the game for the moment of the grab
        } catch (...) {
        }
        session.StartCapture();
        wgc::Direct3D11CaptureFrame frame{nullptr};
        const ULONGLONG t0 = GetTickCount64();
        int seen = 0;
        while (GetTickCount64() - t0 < 1500) {  // the second frame: the first can be one composed before the ask
            if (auto f = pool.TryGetNextFrame()) {
                frame = f;
                if (++seen >= 2)
                    break;
            }
            Sleep(4);
        }
        bool ok = false;
        if (!frame)
            why = "no frame came within 1.5 s";
        else {
            auto access = frame.Surface().as<::Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess>();
            winrt::com_ptr<ID3D11Texture2D> tex;
            access->GetInterface(__uuidof(ID3D11Texture2D), tex.put_void());
            D3D11_TEXTURE2D_DESC td{};
            if (tex)
                tex->GetDesc(&td);
            // the frame is the window's whole frame (DWM bounds); the client area sits inside it
            RECT wr{}, cr{};
            POINT org{0, 0};
            const bool geo = SUCCEEDED(DwmGetWindowAttribute(a.hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &wr, sizeof wr)) && GetClientRect(a.hwnd, &cr) && ClientToScreen(a.hwnd, &org);
            const int offx = geo ? org.x - wr.left : 0, offy = geo ? org.y - wr.top : 0;
            const int cw = geo ? cr.right : static_cast<int>(td.Width), ch = geo ? cr.bottom : static_cast<int>(td.Height);
            RECT c{};
            if (!tex)
                why = "the frame had no texture";
            else if (!crop_rect(a, cw, ch, c))
                why = "the game window is too small";
            else {
                D3D11_BOX box{static_cast<UINT>(std::max(0L, c.left + offx)), static_cast<UINT>(std::max(0L, c.top + offy)), 0,
                              static_cast<UINT>(std::max(0L, c.right + offx)), static_cast<UINT>(std::max(0L, c.bottom + offy)), 1};
                box.right = std::min<UINT>(box.right, td.Width), box.bottom = std::min<UINT>(box.bottom, td.Height);
                if (box.right <= box.left + 8 || box.bottom <= box.top + 8)
                    why = "the crop fell outside the frame";
                else {
                    D3D11_TEXTURE2D_DESC sd{};
                    sd.Width = box.right - box.left, sd.Height = box.bottom - box.top, sd.MipLevels = 1, sd.ArraySize = 1;
                    sd.Format = td.Format, sd.SampleDesc.Count = 1, sd.Usage = D3D11_USAGE_STAGING, sd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
                    winrt::com_ptr<ID3D11Texture2D> stg;
                    if (FAILED(dev->CreateTexture2D(&sd, nullptr, stg.put())))
                        why = "no staging texture";
                    else {
                        ctx->CopySubresourceRegion(stg.get(), 0, 0, 0, 0, tex.get(), 0, &box);
                        D3D11_MAPPED_SUBRESOURCE m{};
                        if (FAILED(ctx->Map(stg.get(), 0, D3D11_MAP_READ, 0, &m)))
                            why = "the frame could not be read";
                        else {
                            ok = shrink(static_cast<const uint8_t*>(m.pData), static_cast<int>(m.RowPitch), static_cast<int>(sd.Width), static_cast<int>(sd.Height), a.out, px, why);
                            ctx->Unmap(stg.get(), 0);
                        }
                    }
                }
            }
        }
        frame = nullptr;
        session.Close();
        pool.Close();
        return ok;
    }
} g_wgc;

// ---- fallback: the screen under the game's client area, Modmee's own windows hidden from capture for the grab
struct Hidden {
    std::vector<HWND> w;
};
BOOL CALLBACK hide_ours(HWND h, LPARAM lp)
{
    auto* hd = reinterpret_cast<std::pair<Hidden*, HWND>*>(lp);
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid != GetCurrentProcessId() || h == hd->second || !IsWindowVisible(h))
        return TRUE;
    wchar_t t[64] = {};
    GetWindowTextW(h, t, 64);
    wchar_t c[64] = {};
    GetClassNameW(h, c, 64);
    if (wcsncmp(t, L"Modmee", 6) != 0 && wcsncmp(c, L"Modmee", 6) != 0 && !(GetWindowLongW(h, GWL_EXSTYLE) & WS_EX_TOOLWINDOW))
        return TRUE;
    DWORD was = 0;
    if (GetWindowDisplayAffinity(h, &was) && was == WDA_NONE && SetWindowDisplayAffinity(h, WDA_EXCLUDEFROMCAPTURE))
        hd->first->w.push_back(h);
    return TRUE;
}
bool screen_grab(const Ask& a, std::vector<uint8_t>& px, std::string& why)
{
    RECT cr{};
    POINT org{0, 0};
    if (!GetClientRect(a.hwnd, &cr) || !ClientToScreen(a.hwnd, &org)) {
        why = "the game window is gone";
        return false;
    }
    RECT c{};
    if (!crop_rect(a, cr.right, cr.bottom, c)) {
        why = "the game window is too small";
        return false;
    }
    const int w = c.right - c.left, h = c.bottom - c.top;
    Hidden hd;
    std::pair<Hidden*, HWND> arg{&hd, a.hwnd};
    EnumWindows(hide_ours, reinterpret_cast<LPARAM>(&arg));
    if (!hd.w.empty())
        Sleep(50);  // a composed frame without them
    HDC scr = GetDC(nullptr), mem = CreateCompatibleDC(scr);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader, bi.bmiHeader.biWidth = w, bi.bmiHeader.biHeight = -h, bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP bm = CreateDIBSection(scr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    bool ok = false;
    if (bm && bits) {
        HGDIOBJ old = SelectObject(mem, bm);
        ok = BitBlt(mem, 0, 0, w, h, scr, org.x + c.left, org.y + c.top, SRCCOPY | CAPTUREBLT) != FALSE;
        SelectObject(mem, old);
        if (!ok)
            why = "the screen could not be read";
        else
            ok = shrink(static_cast<const uint8_t*>(bits), w * 4, w, h, a.out, px, why);
    } else
        why = "no bitmap";
    for (HWND x : hd.w)
        SetWindowDisplayAffinity(x, WDA_NONE);  // always back, whatever happened
    if (bm)
        DeleteObject(bm);
    DeleteDC(mem);
    ReleaseDC(nullptr, scr);
    return ok;
}

void work()
{
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);  // client sizes in real pixels, as the frame
    winrt::init_apartment(winrt::apartment_type::multi_threaded);
    for (;;) {
        Ask a;
        {
            std::unique_lock<std::mutex> lk(g_mx);
            g_cv.wait(lk, [] { return g_quit || !g_q.empty(); });
            if (g_quit)
                break;
            a = std::move(g_q.front());
            g_q.pop_front();
        }
        std::vector<uint8_t> px;
        std::string why, why1;
        bool ok = false;
        const char* way = "";
        if (!IsWindow(a.hwnd))
            why = "the game window is gone";
        else if (IsIconic(a.hwnd))
            why = "the game is minimised";
        else {
            if (g_way != 2) {
                try {
                    ok = g_wgc.grab(a, px, why1);
                } catch (const winrt::hresult_error& e) {
                    char b[64];
                    snprintf(b, sizeof b, "capture error 0x%08lx", static_cast<unsigned long>(e.code()));
                    why1 = b;
                } catch (...) {
                    why1 = "capture error";
                }
                way = "window capture";
                if (ok)
                    g_way = 1;
                else if (g_way == 0 && why1 != "the frame was black")
                    g_way = 2;  // refused at the first try: the screen grab from now on (said in this answer)
            }
            if (!ok && g_way == 2) {
                ok = screen_grab(a, px, why);
                way = why1.empty() ? "screen grab" : nullptr;
                if (!why1.empty())
                    why1 = "screen grab (the window capture does not work here: " + why1 + "; Modmee's windows hidden from the grab)";
            } else if (!ok)
                why = why1;
            if (ok)
                ok = write_png(a.path, px, a.out, why);
        }
        std::lock_guard<std::mutex> lk(g_mx);
        Answer& an = g_ans[a.id];
        an.st = ok ? 1 : -1;
        an.why = ok ? (way ? std::string(way) : why1) : why;
    }
    g_wgc = Wgc{};
    winrt::uninit_apartment();
}
}  // namespace

// The game thread: ask for a picture (0: not asked - the queue is full or stopping). C names: plugin.cpp's code sits in
// an unnamed namespace, these are found from there by their C names.
extern "C" uint32_t mm_tc_ask(HWND hwnd, float cx, float cy, float half, int out, const wchar_t* path)
{
    std::lock_guard<std::mutex> lk(g_mx);
    if (g_quit || g_q.size() >= 8 || !hwnd)
        return 0;
    if (!g_th.joinable())
        g_th = std::thread(work);
    Ask a;
    a.id = ++g_next ? g_next : ++g_next;
    a.hwnd = hwnd, a.cx = cx, a.cy = cy, a.half = half, a.out = std::clamp(out, 32, 512), a.path = path ? path : L"";
    g_ans[a.id] = Answer{};
    g_q.push_back(std::move(a));
    g_cv.notify_one();
    return g_next;
}
// 0 still being taken, 1 written, -1 not (why says why); the answer is forgotten once read
extern "C" int mm_tc_poll(uint32_t id, char* why, int n)
{
    std::lock_guard<std::mutex> lk(g_mx);
    const auto it = g_ans.find(id);
    if (it == g_ans.end())
        return -1;
    const int st = it->second.st;
    if (st) {
        if (why && n > 0)
            snprintf(why, static_cast<size_t>(n), "%s", it->second.why.c_str());
        g_ans.erase(it);
    }
    return st;
}
// the mod unloads: the worker ends (a picture being taken finishes first, at most ~1.5 s)
extern "C" void mm_tc_stop()
{
    {
        std::lock_guard<std::mutex> lk(g_mx);
        g_quit = true;
        g_q.clear();
        g_cv.notify_all();
    }
    if (g_th.joinable())
        g_th.join();
    std::lock_guard<std::mutex> lk(g_mx);
    g_quit = false;
    g_ans.clear();
}
