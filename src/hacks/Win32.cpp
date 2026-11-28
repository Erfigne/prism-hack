// Windows-only helpers (kept apart so <Windows.h> macros don't leak into other files)

#include <Geode/Geode.hpp>

#ifdef GEODE_IS_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <cstring>
#endif

namespace prism::win32 {

    void setHighPriority(bool high) {
#ifdef GEODE_IS_WINDOWS
        SetPriorityClass(GetCurrentProcess(), high ? HIGH_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS);
#endif
    }

    void lockCursor(bool lock) {
#ifdef GEODE_IS_WINDOWS
        static bool locked = false;
        if (!lock) {
            if (locked) {
                ClipCursor(nullptr);
                locked = false;
            }
            return;
        }
        HWND hwnd = GetForegroundWindow();
        if (!hwnd) return;
        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid != GetCurrentProcessId()) {
            if (locked) {
                ClipCursor(nullptr);
                locked = false;
            }
            return;
        }
        RECT rect;
        if (!GetClientRect(hwnd, &rect)) return;
        POINT tl{rect.left, rect.top}, br{rect.right, rect.bottom};
        ClientToScreen(hwnd, &tl);
        ClientToScreen(hwnd, &br);
        RECT screen{tl.x, tl.y, br.x, br.y};
        ClipCursor(&screen);
        locked = true;
#endif
    }

    // rgba: top-down rows of 4 bytes per pixel
    bool copyImageToClipboard(unsigned char const* rgba, int width, int height) {
#ifdef GEODE_IS_WINDOWS
        if (!rgba || width <= 0 || height <= 0) return false;

        size_t pixelBytes = static_cast<size_t>(width) * height * 4;
        HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPINFOHEADER) + pixelBytes);
        if (!mem) return false;

        auto* data = static_cast<unsigned char*>(GlobalLock(mem));
        if (!data) {
            GlobalFree(mem);
            return false;
        }

        BITMAPINFOHEADER header{};
        header.biSize = sizeof(BITMAPINFOHEADER);
        header.biWidth = width;
        header.biHeight = height; // positive = bottom-up rows
        header.biPlanes = 1;
        header.biBitCount = 32;
        header.biCompression = BI_RGB;
        header.biSizeImage = static_cast<DWORD>(pixelBytes);
        std::memcpy(data, &header, sizeof(header));

        unsigned char* out = data + sizeof(BITMAPINFOHEADER);
        for (int y = 0; y < height; y++) {
            unsigned char const* src = rgba + static_cast<size_t>(height - 1 - y) * width * 4;
            unsigned char* dst = out + static_cast<size_t>(y) * width * 4;
            for (int x = 0; x < width; x++) {
                dst[x * 4 + 0] = src[x * 4 + 2]; // B
                dst[x * 4 + 1] = src[x * 4 + 1]; // G
                dst[x * 4 + 2] = src[x * 4 + 0]; // R
                dst[x * 4 + 3] = 255;
            }
        }
        GlobalUnlock(mem);

        if (!OpenClipboard(nullptr)) {
            GlobalFree(mem);
            return false;
        }
        EmptyClipboard();
        bool ok = SetClipboardData(CF_DIB, mem) != nullptr;
        CloseClipboard();
        if (!ok) GlobalFree(mem);
        return ok;
#else
        return false;
#endif
    }
}
