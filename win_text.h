#pragma once

// UTF-8 text in and out of Win32 controls and the clipboard.

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif

#include <windows.h>

#include <string>

std::wstring toWide(const std::string& text);
std::string toUtf8(const std::wstring& text);

std::string getText(HWND control);
void setText(HWND control, const std::string& text);

// Turns < into ∠ as it is typed, keeping the caret in place.
void showAngleSymbol(HWND field);

bool copyToClipboard(HWND owner, const std::string& text);
