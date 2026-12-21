#include "win_text.h"

#include <algorithm>
#include <cstring>

std::wstring toWide(const std::string& text) {
    if (text.empty()) return std::wstring();
    const int length = static_cast<int>(text.size());
    const int size =
        MultiByteToWideChar(CP_UTF8, 0, text.c_str(), length, nullptr, 0);
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), length, result.data(), size);
    return result;
}

std::string toUtf8(const std::wstring& text) {
    if (text.empty()) return std::string();
    const int length = static_cast<int>(text.size());
    const int size = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), length,
                                         nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), length, result.data(), size,
                        nullptr, nullptr);
    return result;
}

namespace {
std::wstring getWideText(HWND control) {
    const int length = GetWindowTextLengthW(control);
    std::wstring text(static_cast<std::size_t>(length) + 1, L'\0');
    text.resize(static_cast<std::size_t>(
        GetWindowTextW(control, text.data(), length + 1)));
    return text;
}
}

std::string getText(HWND control) { return toUtf8(getWideText(control)); }

void setText(HWND control, const std::string& text) {
    const std::wstring wide = toWide(text);
    if (getWideText(control) != wide) SetWindowTextW(control, wide.c_str());
}

void showAngleSymbol(HWND field) {
    std::wstring text = getWideText(field);
    if (text.find(L'<') == std::wstring::npos) return;
    std::replace(text.begin(), text.end(), L'<', L'∠');
    DWORD start = 0;
    DWORD end = 0;
    SendMessageW(field, EM_GETSEL, reinterpret_cast<WPARAM>(&start),
                 reinterpret_cast<LPARAM>(&end));
    SetWindowTextW(field, text.c_str());
    SendMessageW(field, EM_SETSEL, start, static_cast<LPARAM>(end));
}

bool copyToClipboard(HWND owner, const std::string& text) {
    const std::wstring wide = toWide(text);
    const std::size_t bytes = (wide.size() + 1) * sizeof(wchar_t);
    if (!OpenClipboard(owner)) return false;
    EmptyClipboard();
    bool copied = false;
    if (HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes)) {
        if (void* buffer = GlobalLock(memory)) {
            std::memcpy(buffer, wide.c_str(), bytes);
            GlobalUnlock(memory);
            copied = SetClipboardData(CF_UNICODETEXT, memory) != nullptr;
        }
        if (!copied) GlobalFree(memory);  // otherwise the clipboard owns it
    }
    CloseClipboard();
    return copied;
}
