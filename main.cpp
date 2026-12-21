#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include "electrical_types.h"

#include <windows.h>
#include <commdlg.h>
#include <io.h>
#include <shellapi.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {
constexpr int IDI_APP = 101;  // icon resource, see app.rc
constexpr int IDC_INPUT_ZAB = 1001;
constexpr int IDC_INPUT_ZBC = 1002;
constexpr int IDC_INPUT_ZCA = 1003;
constexpr int IDC_INPUT_ZA = 1004;
constexpr int IDC_INPUT_ZB = 1005;
constexpr int IDC_INPUT_ZC = 1006;
constexpr int IDC_RESULT_ZA_RECT = 1011;
constexpr int IDC_RESULT_ZB_RECT = 1012;
constexpr int IDC_RESULT_ZC_RECT = 1013;
constexpr int IDC_RESULT_ZA_POLAR = 1014;
constexpr int IDC_RESULT_ZB_POLAR = 1015;
constexpr int IDC_RESULT_ZC_POLAR = 1016;
constexpr int IDC_RESULT_ZAB_RECT = 1021;
constexpr int IDC_RESULT_ZBC_RECT = 1022;
constexpr int IDC_RESULT_ZCA_RECT = 1023;
constexpr int IDC_RESULT_ZAB_POLAR = 1024;
constexpr int IDC_RESULT_ZBC_POLAR = 1025;
constexpr int IDC_RESULT_ZCA_POLAR = 1026;
constexpr int IDC_OUTPUT = 1030;
constexpr int IDC_DELTA_COMPUTE = 1040;
constexpr int IDC_DELTA_POLAR = 1041;
constexpr int IDC_DELTA_CLEAR = 1042;
constexpr int IDC_WYE_COMPUTE = 1043;
constexpr int IDC_WYE_POLAR = 1044;
constexpr int IDC_WYE_CLEAR = 1045;
constexpr int IDC_OUTPUT_CLEAR = 1046;
constexpr int IDC_OUTPUT_COPY = 1047;
constexpr int IDC_OUTPUT_SAVE = 1048;
constexpr int IDC_OUTPUT_PRINT = 1049;
constexpr int IDC_CONVERT_RECT = 1050;
constexpr int IDC_CONVERT_POLAR = 1051;
constexpr int IDC_CONVERT_TO_POLAR = 1052;
constexpr int IDC_CONVERT_TO_RECT = 1053;
constexpr int IDC_CONVERT_CLEAR = 1054;

HFONT gFontLabel = nullptr;
HFONT gFontInput = nullptr;
HWND gOutput = nullptr;
Rectangular gZa;
Rectangular gZb;
Rectangular gZc;
Rectangular gZab;
Rectangular gZbc;
Rectangular gZca;
bool gDeltaReady = false;
bool gWyeReady = false;

std::wstring toWide(const std::string& text) {
    if (text.empty()) return std::wstring();
    int size = MultiByteToWideChar(CP_UTF8, 0, text.c_str(),
                                   static_cast<int>(text.size()), nullptr, 0);
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(),
                        static_cast<int>(text.size()), result.data(), size);
    return result;
}

std::string toUtf8(HWND control) {
    const int length = GetWindowTextLengthW(control);
    std::wstring wide(static_cast<std::size_t>(length + 1), L'\0');
    GetWindowTextW(control, wide.data(), length + 1);
    wide.resize(length);

    int size = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(),
                                   static_cast<int>(wide.size()), nullptr, 0,
                                   nullptr, nullptr);
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(),
                        static_cast<int>(wide.size()), result.data(), size,
                        nullptr, nullptr);
    return result;
}

void setTextUtf8(HWND control, const std::string& text) {
    SetWindowTextW(control, toWide(text).c_str());
}

std::string getText(HWND control) {
    return toUtf8(control);
}

HWND makeStatic(HWND parent, const wchar_t* text, int x, int y, int width,
                int height, DWORD style = WS_CHILD | WS_VISIBLE) {
    return CreateWindowW(L"STATIC", text, style,
                         x, y, width, height, parent, nullptr,
                         GetModuleHandleW(nullptr), nullptr);
}

HWND makeEdit(HWND parent, int id, int x, int y, int width, int height,
              bool readOnly = false) {
    DWORD style = WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL;
    if (readOnly) style |= ES_READONLY;
    HWND control = CreateWindowW(L"EDIT", L"", style,
                                 x, y, width, height, parent,
                                 reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                 GetModuleHandleW(nullptr), nullptr);
    SendMessageW(control, WM_SETFONT,
                 reinterpret_cast<WPARAM>(gFontInput), TRUE);
    return control;
}

HWND makeButton(HWND parent, const wchar_t* text, int id, int x, int y,
                int width, int height) {
    HWND control = CreateWindowW(L"BUTTON", text,
                                 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                 x, y, width, height, parent,
                                 reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                 GetModuleHandleW(nullptr), nullptr);
    SendMessageW(control, WM_SETFONT,
                 reinterpret_cast<WPARAM>(gFontLabel), TRUE);
    return control;
}

// Draws an impedance block centred on the wire from -> to and rotated to match
// it. The label is placed beside the block, labelOffset pixels from the wire;
// a positive offset is to the right-hand side when travelling from -> to.
void drawImpedance(HDC dc, POINT from, POINT to, const wchar_t* label,
                   double labelOffset) {
    constexpr double halfLength = 36.0;
    constexpr double halfWidth = 11.0;

    const double dx = to.x - from.x;
    const double dy = to.y - from.y;
    const double length = std::hypot(dx, dy);
    if (length == 0.0) return;

    const double ux = dx / length;  // unit vector along the wire
    const double uy = dy / length;
    const double nx = -uy;          // unit vector across the wire
    const double ny = ux;
    const double cx = (from.x + to.x) / 2.0;
    const double cy = (from.y + to.y) / 2.0;

    const auto pointAt = [&](double along, double across) {
        return POINT{std::lround(cx + ux * along + nx * across),
                     std::lround(cy + uy * along + ny * across)};
    };

    const POINT block[] = {pointAt(-halfLength, -halfWidth),
                           pointAt(halfLength, -halfWidth),
                           pointAt(halfLength, halfWidth),
                           pointAt(-halfLength, halfWidth)};
    Polygon(dc, block, 4);

    const POINT center = pointAt(0.0, labelOffset);
    RECT labelRect = {center.x - 30, center.y - 10,
                      center.x + 30, center.y + 10};
    DrawTextW(dc, label, -1, &labelRect,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}
void drawCircuitDiagram(HDC dc) {
    SetBkMode(dc, TRANSPARENT);

    HFONT titleFont = CreateFontW(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                  CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                  DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT labelFont = CreateFontW(15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                  CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                  DEFAULT_PITCH | FF_SWISS, L"Consolas");
    HFONT oldFont = static_cast<HFONT>(SelectObject(dc, titleFont));

    const int left = 348;
    const int right = 742;
    const int top = 72;
    const int bottom = 580;

    HBRUSH panelBrush = CreateSolidBrush(RGB(13, 17, 23));
    HPEN panelPen = CreatePen(PS_SOLID, 2, RGB(61, 68, 112));
    HGDIOBJ oldBrush = SelectObject(dc, panelBrush);
    HGDIOBJ oldPen = SelectObject(dc, panelPen);
    RoundRect(dc, left, top, right, bottom, 10, 10);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(panelBrush);
    DeleteObject(panelPen);

    RECT diagramTitle = {left, top + 8, right, top + 38};
    SetTextColor(dc, RGB(255, 213, 79));
    DrawTextW(dc, L"Circuit Diagram", -1, &diagramTitle,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(dc, labelFont);
    HPEN orangePen = CreatePen(PS_SOLID, 3, RGB(255, 112, 67));
    HPEN bluePen = CreatePen(PS_SOLID, 3, RGB(66, 165, 245));
    HPEN whitePen = CreatePen(PS_SOLID, 2, RGB(232, 234, 246));
    HBRUSH orangeBrush = CreateSolidBrush(RGB(255, 112, 67));
    HBRUSH blueBrush = CreateSolidBrush(RGB(66, 165, 245));

    // The neutral point is the centroid of the delta triangle.
    const POINT busA = {(left + right) / 2, 150};
    const POINT busB = {busA.x + 161, 492};
    const POINT busC = {busA.x - 161, 492};
    const POINT wyeCenter = {(busA.x + busB.x + busC.x) / 3,
                             (busA.y + busB.y + busC.y) / 3};
    // Delta triangle
    SelectObject(dc, orangePen);
    MoveToEx(dc, busA.x, busA.y, nullptr);
    LineTo(dc, busB.x, busB.y);
    LineTo(dc, busC.x, busC.y);
    LineTo(dc, busA.x, busA.y);

    // Wye network
    SelectObject(dc, bluePen);
    MoveToEx(dc, wyeCenter.x, wyeCenter.y, nullptr);
    LineTo(dc, busA.x, busA.y);
    MoveToEx(dc, wyeCenter.x, wyeCenter.y, nullptr);
    LineTo(dc, busB.x, busB.y);
    MoveToEx(dc, wyeCenter.x, wyeCenter.y, nullptr);
    LineTo(dc, busC.x, busC.y);

    // Neutral junction
    HBRUSH junctionBrush = CreateSolidBrush(RGB(66, 165, 245));
    SelectObject(dc, junctionBrush);
    SelectObject(dc, whitePen);
    Ellipse(dc, wyeCenter.x - 8, wyeCenter.y - 8,
            wyeCenter.x + 8, wyeCenter.y + 8);

    // Delta impedances, labelled outside the triangle
    SelectObject(dc, orangeBrush);
    SetTextColor(dc, RGB(255, 112, 67));
    drawImpedance(dc, busA, busB, L"Zab", -32.0);
    drawImpedance(dc, busB, busC, L"Zbc", -24.0);
    drawImpedance(dc, busC, busA, L"Zca", -32.0);

    // Wye impedances
    SelectObject(dc, blueBrush);
    SetTextColor(dc, RGB(66, 165, 245));
    drawImpedance(dc, wyeCenter, busA, L"Za", 26.0);
    drawImpedance(dc, wyeCenter, busB, L"Zb", -26.0);
    drawImpedance(dc, wyeCenter, busC, L"Zc", 26.0);

    // Bus labels, centred on their corners
    SetTextColor(dc, RGB(255, 213, 79));
    const auto drawBusLabel = [&](POINT bus, int offsetY, const wchar_t* text) {
        RECT rect = {bus.x - 34, bus.y + offsetY - 10,
                     bus.x + 34, bus.y + offsetY + 10};
        DrawTextW(dc, text, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    };
    drawBusLabel(busA, -18, L"Bus A");
    drawBusLabel(busB, 24, L"Bus B");
    drawBusLabel(busC, 24, L"Bus C");
    // Delta / Wye legend
    SetTextColor(dc, RGB(255, 112, 67));
    RECT textRect = {365, 548, 470, 568};
    DrawTextW(dc, L"DELTA", -1, &textRect,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    SetTextColor(dc, RGB(66, 165, 245));
    textRect = {620, 548, 725, 568};
    DrawTextW(dc, L"WYE", -1, &textRect,
              DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    // Deselect our pens and brushes first; selected objects cannot be deleted.
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldFont);
    DeleteObject(titleFont);
    DeleteObject(labelFont);
    DeleteObject(orangePen);
    DeleteObject(bluePen);
    DeleteObject(whitePen);
    DeleteObject(orangeBrush);
    DeleteObject(blueBrush);
    DeleteObject(junctionBrush);
}

void appendOutput(const std::string& text) {
    int length = GetWindowTextLengthW(gOutput);
    std::wstring existing(static_cast<std::size_t>(length + 1), L'\0');
    GetWindowTextW(gOutput, existing.data(), length + 1);
    existing.resize(length);
    existing.append(toWide(text));
    existing.append(L"\r\n");
    SetWindowTextW(gOutput, existing.c_str());
    SendMessageW(gOutput, EM_SETSEL, static_cast<WPARAM>(-1),
                 static_cast<LPARAM>(-1));
    SendMessageW(gOutput, EM_SCROLLCARET, 0, 0);
}

void showError(const std::string& title, const std::string& message) {
    MessageBoxW(GetActiveWindow(), toWide(message).c_str(),
                toWide(title).c_str(), MB_OK | MB_ICONERROR);
}

void clearDelta(HWND parent) {
    for (int id : {IDC_INPUT_ZAB, IDC_INPUT_ZBC, IDC_INPUT_ZCA,
                   IDC_RESULT_ZA_RECT, IDC_RESULT_ZB_RECT, IDC_RESULT_ZC_RECT,
                   IDC_RESULT_ZA_POLAR, IDC_RESULT_ZB_POLAR, IDC_RESULT_ZC_POLAR}) {
        SetWindowTextW(GetDlgItem(parent, id), L"");
    }
    gDeltaReady = false;
}

void clearWye(HWND parent) {
    for (int id : {IDC_INPUT_ZA, IDC_INPUT_ZB, IDC_INPUT_ZC,
                   IDC_RESULT_ZAB_RECT, IDC_RESULT_ZBC_RECT, IDC_RESULT_ZCA_RECT,
                   IDC_RESULT_ZAB_POLAR, IDC_RESULT_ZBC_POLAR, IDC_RESULT_ZCA_POLAR}) {
        SetWindowTextW(GetDlgItem(parent, id), L"");
    }
    gWyeReady = false;
}

void computeDelta(HWND parent) {
    Rectangular zab, zbc, zca;
    if (!parseRectangular(getText(GetDlgItem(parent, IDC_INPUT_ZAB)), zab) ||
        !parseRectangular(getText(GetDlgItem(parent, IDC_INPUT_ZBC)), zbc) ||
        !parseRectangular(getText(GetDlgItem(parent, IDC_INPUT_ZCA)), zca)) {
        showError("Invalid Input",
                  "Enter all Delta impedances in rectangular form: a+jb or a-jb.");
        return;
    }

    if (!deltaToWye(zab, zbc, zca, gZa, gZb, gZc)) {
        showError("Calculation Error",
                  "The Delta impedance sum or denominator is zero.");
        return;
    }

    setTextUtf8(GetDlgItem(parent, IDC_RESULT_ZA_RECT), formatRectangular(gZa));
    setTextUtf8(GetDlgItem(parent, IDC_RESULT_ZB_RECT), formatRectangular(gZb));
    setTextUtf8(GetDlgItem(parent, IDC_RESULT_ZC_RECT), formatRectangular(gZc));
    for (int id : {IDC_RESULT_ZA_POLAR, IDC_RESULT_ZB_POLAR, IDC_RESULT_ZC_POLAR}) {
        SetWindowTextW(GetDlgItem(parent, id), L"");
    }
    gDeltaReady = true;

    std::ostringstream output;
    output << "DELTA -> WYE (Rectangular)\r\n"
           << "Za = " << formatRectangular(gZa) << "\r\n"
           << "Zb = " << formatRectangular(gZb) << "\r\n"
           << "Zc = " << formatRectangular(gZc);
    appendOutput(output.str());
}

void computeDeltaPolar(HWND parent) {
    if (!gDeltaReady) {
        showError("No Data", "Compute the Delta -> Wye result first.");
        return;
    }
    setTextUtf8(GetDlgItem(parent, IDC_RESULT_ZA_POLAR), formatPolar(gZa));
    setTextUtf8(GetDlgItem(parent, IDC_RESULT_ZB_POLAR), formatPolar(gZb));
    setTextUtf8(GetDlgItem(parent, IDC_RESULT_ZC_POLAR), formatPolar(gZc));

    std::ostringstream output;
    output << "DELTA -> WYE (Polar)\r\n"
           << "Za = " << formatPolar(gZa) << "\r\n"
           << "Zb = " << formatPolar(gZb) << "\r\n"
           << "Zc = " << formatPolar(gZc);
    appendOutput(output.str());
}

void computeWye(HWND parent) {
    Rectangular za, zb, zc;
    if (!parseRectangular(getText(GetDlgItem(parent, IDC_INPUT_ZA)), za) ||
        !parseRectangular(getText(GetDlgItem(parent, IDC_INPUT_ZB)), zb) ||
        !parseRectangular(getText(GetDlgItem(parent, IDC_INPUT_ZC)), zc)) {
        showError("Invalid Input",
                  "Enter all Wye impedances in rectangular form: a+jb or a-jb.");
        return;
    }
    if (!wyeToDelta(za, zb, zc, gZab, gZbc, gZca)) {
        showError("Calculation Error",
                  "One or more Wye impedances is zero.");
        return;
    }
    setTextUtf8(GetDlgItem(parent, IDC_RESULT_ZAB_RECT), formatRectangular(gZab));
    setTextUtf8(GetDlgItem(parent, IDC_RESULT_ZBC_RECT), formatRectangular(gZbc));
    setTextUtf8(GetDlgItem(parent, IDC_RESULT_ZCA_RECT), formatRectangular(gZca));
    for (int id : {IDC_RESULT_ZAB_POLAR, IDC_RESULT_ZBC_POLAR, IDC_RESULT_ZCA_POLAR}) {
        SetWindowTextW(GetDlgItem(parent, id), L"");
    }
    gWyeReady = true;

    std::ostringstream output;
    output << "WYE -> DELTA (Rectangular)\r\n"
           << "Zab = " << formatRectangular(gZab) << "\r\n"
           << "Zbc = " << formatRectangular(gZbc) << "\r\n"
           << "Zca = " << formatRectangular(gZca);
    appendOutput(output.str());
}

void computeWyePolar(HWND parent) {
    if (!gWyeReady) {
        showError("No Data", "Compute the Wye -> Delta result first.");
        return;
    }
    setTextUtf8(GetDlgItem(parent, IDC_RESULT_ZAB_POLAR), formatPolar(gZab));
    setTextUtf8(GetDlgItem(parent, IDC_RESULT_ZBC_POLAR), formatPolar(gZbc));
    setTextUtf8(GetDlgItem(parent, IDC_RESULT_ZCA_POLAR), formatPolar(gZca));

    std::ostringstream output;
    output << "WYE -> DELTA (Polar)\r\n"
           << "Zab = " << formatPolar(gZab) << "\r\n"
           << "Zbc = " << formatPolar(gZbc) << "\r\n"
           << "Zca = " << formatPolar(gZca);
    appendOutput(output.str());
}

void convertRectToPolar(HWND parent) {
    Rectangular value;
    if (!parseRectangular(getText(GetDlgItem(parent, IDC_CONVERT_RECT)), value)) {
        showError("Invalid Input",
                  "Enter the value in rectangular form: a+jb or a-jb.");
        return;
    }
    const std::string polar = formatPolar(value);
    setTextUtf8(GetDlgItem(parent, IDC_CONVERT_POLAR), polar);
    appendOutput("RECTANGULAR -> POLAR\r\n" + formatRectangular(value) +
                 " = " + polar);
}

void convertPolarToRect(HWND parent) {
    const std::string text = getText(GetDlgItem(parent, IDC_CONVERT_POLAR));
    Polar polar;
    if (!parsePolar(text, polar)) {
        showError("Invalid Input",
                  "Enter the value in polar form, with the angle in degrees: "
                  "5\xE2\x88\xA0" "53.13 or 5<53.13.");
        return;
    }
    const std::string rectangular = formatRectangular(toRectangular(polar));
    setTextUtf8(GetDlgItem(parent, IDC_CONVERT_RECT), rectangular);
    appendOutput("POLAR -> RECTANGULAR\r\n" + text + " = " + rectangular);
}

void clearConverter(HWND parent) {
    SetWindowTextW(GetDlgItem(parent, IDC_CONVERT_RECT), L"");
    SetWindowTextW(GetDlgItem(parent, IDC_CONVERT_POLAR), L"");
}

void copyOutput() {
    int length = GetWindowTextLengthW(gOutput);
    if (length == 0) return;
    std::wstring text(static_cast<std::size_t>(length + 1), L'\0');
    GetWindowTextW(gOutput, text.data(), length + 1);
    if (OpenClipboard(gOutput)) {
        EmptyClipboard();
        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE,
                                     (text.size() + 1) * sizeof(wchar_t));
        if (memory) {
            void* buffer = GlobalLock(memory);
            if (buffer) {
                wcscpy_s(static_cast<wchar_t*>(buffer), text.size() + 1,
                         text.c_str());
                GlobalUnlock(memory);
                SetClipboardData(CF_UNICODETEXT, memory);
            }
        }
        CloseClipboard();
    }
}

void saveOutput(HWND parent) {
    wchar_t path[MAX_PATH] = L"solution.txt";
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = parent;
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrFilter = L"Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
    dialog.lpstrDefExt = L"txt";
    dialog.Flags = OFN_OVERWRITEPROMPT;
    if (!GetSaveFileNameW(&dialog)) return;

    const int length = GetWindowTextLengthW(gOutput);
    std::wstring text(static_cast<std::size_t>(length + 1), L'\0');
    GetWindowTextW(gOutput, text.data(), length + 1);
    std::ofstream file(path, std::ios::out | std::ios::binary);
    if (!file) {
        showError("Save Error", "Could not create the output file.");
        return;
    }
    file << toUtf8(gOutput);
    MessageBoxW(parent, L"Solution saved.", L"Saved", MB_OK | MB_ICONINFORMATION);
}

void printOutput(HWND parent) {
    const int length = GetWindowTextLengthW(gOutput);
    if (length == 0) {
        showError("Nothing to Print", "The solution box is empty.");
        return;
    }
    wchar_t tempPath[MAX_PATH];
    wchar_t tempName[MAX_PATH];
    GetTempPathW(MAX_PATH, tempPath);
    GetTempFileNameW(tempPath, L"DWY", 0, tempName);
    std::ofstream file(tempName, std::ios::out | std::ios::binary);
    if (!file) {
        showError("Print Error", "Could not create a temporary print file.");
        return;
    }
    file << toUtf8(gOutput);
    file.close();
    ShellExecuteW(parent, L"print", tempName, nullptr, nullptr, SW_SHOWNORMAL);
}

LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam,
                            LPARAM lParam) {
    switch (message) {
    case WM_CREATE: {
        gFontLabel = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                 CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                 DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        gFontInput = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                 CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                 DEFAULT_PITCH | FF_DONTCARE, L"Consolas");

        makeStatic(window, L"DELTA <-> WYE CONVERTER", 20, 12, 500, 28,
                   WS_CHILD | WS_VISIBLE | SS_CENTER);
        makeStatic(window, L"Enter impedances as a+jb or a-jb",
                   20, 42, 500, 22, WS_CHILD | WS_VISIBLE | SS_CENTER);

        makeStatic(window, L"DELTA -> WYE", 20, 75, 220, 24);
        const int leftX = 20;
        makeStatic(window, L"Zab", leftX, 110, 50, 22);
        makeStatic(window, L"Zbc", leftX, 145, 50, 22);
        makeStatic(window, L"Zca", leftX, 180, 50, 22);
        makeEdit(window, IDC_INPUT_ZAB, leftX + 55, 106, 270, 26);
        makeEdit(window, IDC_INPUT_ZBC, leftX + 55, 141, 270, 26);
        makeEdit(window, IDC_INPUT_ZCA, leftX + 55, 176, 270, 26);
        setTextUtf8(GetDlgItem(window, IDC_INPUT_ZAB), "3+j4");
        setTextUtf8(GetDlgItem(window, IDC_INPUT_ZBC), "5-j2");
        setTextUtf8(GetDlgItem(window, IDC_INPUT_ZCA), "6+j1");
        makeButton(window, L"COMPUTE", IDC_DELTA_COMPUTE, leftX, 215, 110, 32);
        makeButton(window, L"Clear", IDC_DELTA_CLEAR, leftX + 118, 215, 90, 32);

        makeStatic(window, L"Wye Results (a +/- jb)", leftX, 260, 260, 22);
        makeStatic(window, L"Za", leftX, 292, 50, 22);
        makeStatic(window, L"Zb", leftX, 327, 50, 22);
        makeStatic(window, L"Zc", leftX, 362, 50, 22);
        makeEdit(window, IDC_RESULT_ZA_RECT, leftX + 55, 288, 270, 26, true);
        makeEdit(window, IDC_RESULT_ZB_RECT, leftX + 55, 323, 270, 26, true);
        makeEdit(window, IDC_RESULT_ZC_RECT, leftX + 55, 358, 270, 26, true);
        makeButton(window, L"Convert to Polar", IDC_DELTA_POLAR,
                   leftX, 397, 145, 32);
        makeStatic(window, L"Wye Results (polar)", leftX, 442, 260, 22);
        makeStatic(window, L"Za", leftX, 474, 50, 22);
        makeStatic(window, L"Zb", leftX, 509, 50, 22);
        makeStatic(window, L"Zc", leftX, 544, 50, 22);
        makeEdit(window, IDC_RESULT_ZA_POLAR, leftX + 55, 470, 270, 26, true);
        makeEdit(window, IDC_RESULT_ZB_POLAR, leftX + 55, 505, 270, 26, true);
        makeEdit(window, IDC_RESULT_ZC_POLAR, leftX + 55, 540, 270, 26, true);

        makeStatic(window, L"WYE -> DELTA", 760, 75, 220, 24);
        const int rightX = 760;
        makeStatic(window, L"Za", rightX, 110, 50, 22);
        makeStatic(window, L"Zb", rightX, 145, 50, 22);
        makeStatic(window, L"Zc", rightX, 180, 50, 22);
        makeEdit(window, IDC_INPUT_ZA, rightX + 55, 106, 270, 26);
        makeEdit(window, IDC_INPUT_ZB, rightX + 55, 141, 270, 26);
        makeEdit(window, IDC_INPUT_ZC, rightX + 55, 176, 270, 26);
        setTextUtf8(GetDlgItem(window, IDC_INPUT_ZA), "1+j1");
        setTextUtf8(GetDlgItem(window, IDC_INPUT_ZB), "2+j0");
        setTextUtf8(GetDlgItem(window, IDC_INPUT_ZC), "3+j2");
        makeButton(window, L"COMPUTE", IDC_WYE_COMPUTE, rightX, 215, 110, 32);
        makeButton(window, L"Clear", IDC_WYE_CLEAR, rightX + 118, 215, 90, 32);

        makeStatic(window, L"Delta Results (a +/- jb)", rightX, 260, 260, 22);
        makeStatic(window, L"Zab", rightX, 292, 50, 22);
        makeStatic(window, L"Zbc", rightX, 327, 50, 22);
        makeStatic(window, L"Zca", rightX, 362, 50, 22);
        makeEdit(window, IDC_RESULT_ZAB_RECT, rightX + 55, 288, 270, 26, true);
        makeEdit(window, IDC_RESULT_ZBC_RECT, rightX + 55, 323, 270, 26, true);
        makeEdit(window, IDC_RESULT_ZCA_RECT, rightX + 55, 358, 270, 26, true);
        makeButton(window, L"Convert to Polar", IDC_WYE_POLAR,
                   rightX, 397, 145, 32);
        makeStatic(window, L"Delta Results (polar)", rightX, 442, 260, 22);
        makeStatic(window, L"Zab", rightX, 474, 50, 22);
        makeStatic(window, L"Zbc", rightX, 509, 50, 22);
        makeStatic(window, L"Zca", rightX, 544, 50, 22);
        makeEdit(window, IDC_RESULT_ZAB_POLAR, rightX + 55, 470, 270, 26, true);
        makeEdit(window, IDC_RESULT_ZBC_POLAR, rightX + 55, 505, 270, 26, true);
        makeEdit(window, IDC_RESULT_ZCA_POLAR, rightX + 55, 540, 270, 26, true);

        makeStatic(window, L"RECTANGULAR <-> POLAR", rightX, 594, 325, 22);
        makeStatic(window, L"Rect", rightX, 629, 50, 22);
        makeStatic(window, L"Polar", rightX, 664, 50, 22);
        makeEdit(window, IDC_CONVERT_RECT, rightX + 55, 625, 270, 26);
        makeEdit(window, IDC_CONVERT_POLAR, rightX + 55, 660, 270, 26);
        setTextUtf8(GetDlgItem(window, IDC_CONVERT_RECT), "3+j4");
        makeButton(window, L"To Polar", IDC_CONVERT_TO_POLAR,
                   rightX, 697, 110, 32);
        makeButton(window, L"To Rect", IDC_CONVERT_TO_RECT,
                   rightX + 118, 697, 110, 32);
        makeButton(window, L"Clear", IDC_CONVERT_CLEAR,
                   rightX + 236, 697, 89, 32);
        makeStatic(window, L"Type polar as 5<53.13 (degrees)",
                   rightX, 738, 325, 22);

        makeButton(window, L"Clear Solution", IDC_OUTPUT_CLEAR, 20, 590, 120, 28);
        makeButton(window, L"Copy", IDC_OUTPUT_COPY, 148, 590, 70, 28);
        makeButton(window, L"Save As", IDC_OUTPUT_SAVE, 226, 590, 90, 28);
        makeButton(window, L"Print", IDC_OUTPUT_PRINT, 324, 590, 70, 28);
        gOutput = CreateWindowW(L"EDIT", L"",
                                WS_CHILD | WS_VISIBLE | WS_BORDER |
                                ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL,
                                20, 625, 722, 135, window,
                                reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_OUTPUT)),
                                GetModuleHandleW(nullptr), nullptr);
        SendMessageW(gOutput, WM_SETFONT,
                     reinterpret_cast<WPARAM>(gFontInput), TRUE);
        setTextUtf8(gOutput,
                    "Ready. Enter impedances in a +/- jb form and press COMPUTE.\r\n");
        break;
    }

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_DELTA_COMPUTE: computeDelta(window); break;
        case IDC_DELTA_POLAR: computeDeltaPolar(window); break;
        case IDC_DELTA_CLEAR: clearDelta(window); break;
        case IDC_WYE_COMPUTE: computeWye(window); break;
        case IDC_WYE_POLAR: computeWyePolar(window); break;
        case IDC_WYE_CLEAR: clearWye(window); break;
        case IDC_CONVERT_TO_POLAR: convertRectToPolar(window); break;
        case IDC_CONVERT_TO_RECT: convertPolarToRect(window); break;
        case IDC_CONVERT_CLEAR: clearConverter(window); break;
        case IDC_OUTPUT_CLEAR: SetWindowTextW(gOutput, L""); break;
        case IDC_OUTPUT_COPY: copyOutput(); break;
        case IDC_OUTPUT_SAVE: saveOutput(window); break;
        case IDC_OUTPUT_PRINT: printOutput(window); break;
        }
        break;

    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(window, &paint);
        drawCircuitDiagram(dc);
        EndPaint(window, &paint);
        break;
    }

    case WM_DESTROY:
        if (gFontLabel) DeleteObject(gFontLabel);
        if (gFontInput) DeleteObject(gFontInput);
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
    return 0;
}

// Reads three impedances, in polar form if polarInput is set and rectangular
// form otherwise. Reports the problem and returns false if any is invalid.
bool parseImpedances(char* const values[], bool polarInput, Rectangular& first,
                     Rectangular& second, Rectangular& third) {
    Rectangular* const results[] = {&first, &second, &third};
    for (int i = 0; i < 3; ++i) {
        if (polarInput) {
            Polar polar;
            if (!parsePolar(values[i], polar)) {
                std::cerr << "Invalid polar impedance\n";
                return false;
            }
            *results[i] = toRectangular(polar);
        } else if (!parseRectangular(values[i], *results[i])) {
            std::cerr << "Invalid rectangular impedance\n";
            return false;
        }
    }
    return true;
}

int runConsole(int argc, char* argv[]) {
    if (argc < 2) return -1;
    std::string command = argv[1];
    const bool polarInput =
        argc == 6 && std::string(argv[2]) == "--polar-input";

    if (command == "--rect-to-polar" && argc == 3) {
        Rectangular value;
        if (!parseRectangular(argv[2], value)) {
            std::cerr << "Invalid rectangular value\n";
            return 1;
        }
        std::cout << "Result:\n" << formatRectangular(value) << " = "
                  << formatPolar(value) << '\n';
        return 0;
    }

    if (command == "--polar-to-rect" && argc == 3) {
        Polar polar;
        if (!parsePolar(argv[2], polar)) {
            std::cerr << "Invalid polar value\n";
            return 1;
        }
        std::cout << "Result:\n" << formatRectangular(toRectangular(polar)) << '\n';
        return 0;
    }

    if (command == "--delta" && (argc == 5 || polarInput)) {
        Rectangular zab, zbc, zca, za, zb, zc;
        if (!parseImpedances(argv + (polarInput ? 3 : 2), polarInput,
                             zab, zbc, zca)) {
            return 1;
        }
        if (!deltaToWye(zab, zbc, zca, za, zb, zc)) {
            std::cerr << "Zero denominator\n";
            return 1;
        }
        // The output is in the order Za, Zb, Zc to match the input order of Zab, Zbc, Zca.
        std::cout << "Results:\n";
        std::cout << "Za=" << formatRectangular(za)
                  << " (" << formatPolar(za) << ")\n";
        std::cout << "Zb=" << formatRectangular(zb)
                  << " (" << formatPolar(zb) << ")\n";
        std::cout << "Zc=" << formatRectangular(zc)
                  << " (" << formatPolar(zc) << ")\n";
        return 0;
    }

    if (command == "--wye" && (argc == 5 || polarInput)) {
        Rectangular za, zb, zc, zab, zbc, zca;
        if (!parseImpedances(argv + (polarInput ? 3 : 2), polarInput,
                             za, zb, zc)) {
            return 1;
        }
        if (!wyeToDelta(za, zb, zc, zab, zbc, zca)) {
            std::cerr << "Zero Wye impedance\n";
            return 1;
        }
        // The output is in the order Zab, Zbc, Zca to match the input order of Za, Zb, Zc.
        std::cout << "Results:\n";
        std::cout << "Zab=" << formatRectangular(zab)
                  << " (" << formatPolar(zab) << ")\n";
        std::cout << "Zbc=" << formatRectangular(zbc)
                  << " (" << formatPolar(zbc) << ")\n";
        std::cout << "Zca=" << formatRectangular(zca)
                  << " (" << formatPolar(zca) << ")\n";
        return 0;
    }

    std::cerr
        << "Usage:\n"
        << "  DeltaWyeConverter.exe --delta Zab Zbc Zca\n"
        << "  DeltaWyeConverter.exe --delta --polar-input Zab Zbc Zca\n"
        << "  DeltaWyeConverter.exe --wye Za Zb Zc\n"
        << "  DeltaWyeConverter.exe --wye --polar-input Za Zb Zc\n"
        << "  DeltaWyeConverter.exe --rect-to-polar \"3+j4\"\n"
        << "  DeltaWyeConverter.exe --polar-to-rect \"5<53.13\"\n"
        << "Polar values are \"r<angle\" in degrees; the angle symbol also works.\n";
    return 1;
}

// The program is linked as a GUI application so no console window opens with
// it. For command-line use, send output to the console it was started from,
// unless the output has been redirected to a file or pipe.
void attachParentConsole() {
    const bool needOut = _fileno(stdout) < 0;
    const bool needErr = _fileno(stderr) < 0;
    if ((!needOut && !needErr) || !AttachConsole(ATTACH_PARENT_PROCESS)) return;
    if (needOut && std::freopen("CONOUT$", "w", stdout)) std::cout.clear();
    if (needErr && std::freopen("CONOUT$", "w", stderr)) std::cerr.clear();
}

// Classic console windows draw a box for characters missing from their font,
// and the usual fonts (Consolas, Lucida Console) have no angle symbol. Returns
// true only when stdout is such a window. Files, pipes and modern terminals,
// which borrow missing characters from other fonts, get the real symbol.
bool consoleLacksAngleSymbol() {
    const int descriptor = _fileno(stdout);
    if (descriptor < 0 || !_isatty(descriptor)) return false;

    wchar_t className[64] = L"";
    GetClassNameW(GetConsoleWindow(), className, 64);
    if (std::wstring(className) != L"ConsoleWindowClass") return false;

    CONSOLE_FONT_INFOEX info{};
    info.cbSize = sizeof(info);
    // Reading the font needs read access, which stdout does not have.
    const HANDLE console = CreateFileW(
        L"CONOUT$", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (console == INVALID_HANDLE_VALUE) return false;
    const BOOL haveFont = GetCurrentConsoleFontEx(console, FALSE, &info);
    CloseHandle(console);
    if (!haveFont) return true;

    HDC dc = CreateCompatibleDC(nullptr);
    HFONT font = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                             info.FontFamily & 0xF0, info.FaceName);
    HGDIOBJ oldFont = SelectObject(dc, font);
    WORD glyph = 0xFFFF;
    const DWORD count = GetGlyphIndicesW(dc, L"\u2220", 1, &glyph,
                                         GGI_MARK_NONEXISTING_GLYPHS);
    SelectObject(dc, oldFont);
    DeleteObject(font);
    DeleteDC(dc);
    return count != 1 || glyph == 0xFFFF;
}

// Runs the command, printing angles as 5<53.13 if the console cannot draw the
// angle symbol.
int runConsoleForDisplay(int argc, char* argv[]) {
    if (!consoleLacksAngleSymbol()) return runConsole(argc, argv);

    std::ostringstream captured;
    std::streambuf* original = std::cout.rdbuf(captured.rdbuf());
    const int result = runConsole(argc, argv);
    std::cout.rdbuf(original);

    const std::string angle = "\xE2\x88\xA0";
    std::string text = captured.str();
    for (std::size_t at = text.find(angle); at != std::string::npos;
         at = text.find(angle, at + 1)) {
        text.replace(at, angle.size(), "<");
    }
    std::cout << text;
    return result;
}

// The arguments given to main() are in the system's ANSI code page, which has no
// angle symbol. Returns them as UTF-8, taken from the Unicode command line.
std::vector<std::string> utf8Arguments() {
    std::vector<std::string> arguments;
    int count = 0;
    LPWSTR* wide = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!wide) return arguments;
    for (int i = 0; i < count; ++i) {
        const int size = WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, nullptr,
                                             0, nullptr, nullptr);
        std::string text(static_cast<std::size_t>(size), '\0');
        WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, text.data(), size,
                            nullptr, nullptr);
        if (!text.empty()) text.pop_back();  // the terminating null
        arguments.push_back(text);
    }
    LocalFree(wide);
    return arguments;
}

int runGui() {
    HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    windowClass.hbrBackground =
        reinterpret_cast<HBRUSH>(GetStockObject(LTGRAY_BRUSH));
    windowClass.lpszClassName = L"DeltaWyeConverterCpp";
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    const auto loadIcon = [&](int widthMetric, int heightMetric) {
        return static_cast<HICON>(LoadImageW(
            instance, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
            GetSystemMetrics(widthMetric), GetSystemMetrics(heightMetric),
            LR_DEFAULTCOLOR));
    };
    windowClass.hIcon = loadIcon(SM_CXICON, SM_CYICON);
    windowClass.hIconSm = loadIcon(SM_CXSMICON, SM_CYSMICON);
    if (!RegisterClassExW(&windowClass)) return 1;

    HWND window = CreateWindowW(
        L"DeltaWyeConverterCpp",
        L"DELTA <-> WYE CONVERTER",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 1100, 800,
        nullptr, nullptr, instance, nullptr);
    if (!window) return 1;

    ShowWindow(window, SW_SHOW);
    UpdateWindow(window);

    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return static_cast<int>(message.wParam);
}
}

int main(int argc, char* argv[]) {
    if (argc > 1) {
        attachParentConsole();
        // Output is UTF-8 (for the angle symbol). Switch the console to match,
        // then put the user's setting back.
        const UINT oldCodePage = GetConsoleOutputCP();  // 0 without a console
        if (oldCodePage) SetConsoleOutputCP(CP_UTF8);
        std::vector<std::string> arguments = utf8Arguments();
        std::vector<char*> pointers;
        for (std::string& argument : arguments) {
            pointers.push_back(argument.data());
        }
        const int result =
            pointers.empty()
                ? runConsoleForDisplay(argc, argv)
                : runConsoleForDisplay(static_cast<int>(pointers.size()),
                                       pointers.data());
        std::cout.flush();
        if (oldCodePage) SetConsoleOutputCP(oldCodePage);
        return result;
    }
    return runGui();
}
