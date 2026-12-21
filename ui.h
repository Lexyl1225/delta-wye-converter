#pragma once

// The design system: colors, fonts, spacing and themed controls shared by every
// panel. Panels work in 96-DPI units; Ui scales them to the monitor.

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif

#include <windows.h>
#include <commctrl.h>
#include <objidl.h>

#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>

namespace Gdiplus {
using std::max;
using std::min;
}
#include <gdiplus.h>

struct Theme {
    bool dark;
    COLORREF background;
    COLORREF card;
    COLORREF result;       // highlighted result cards
    COLORREF field;
    COLORREF border;
    COLORREF fieldBorder;
    COLORREF text;
    COLORREF muted;
    COLORREF accent;
    COLORREF onAccent;
    COLORREF hover;
    COLORREF error;
    COLORREF delta;
    COLORREF wye;
};

enum class Surface { Background, Card, Result };
enum class Role { Title, Heading, Body, Muted, Error, Value };
enum class ButtonKind { Normal, Primary };

struct Box {
    int x, y, width, height;
};

Gdiplus::Color toGdiplus(COLORREF color);

class Ui {
public:
    static constexpr int kMargin = 12;    // between cards
    static constexpr int kPadding = 14;   // inside cards
    static constexpr int kRow = 30;       // height of fields and buttons

    ~Ui();
    void attach(HWND window);
    void setDpi(UINT dpi);
    void setDark(bool dark);
    const Theme& theme() const { return theme_; }
    HWND window() const { return window_; }
    int px(int value) const { return MulDiv(value, static_cast<int>(dpi_), 96); }
    int dip(int value) const { return MulDiv(value, 96, static_cast<int>(dpi_)); }

    // Controls. Create a label just before its field: screen readers use it as
    // the field's name.
    HWND label(const std::wstring& text, Role role, Surface surface,
               DWORD alignment = SS_LEFT);
    HWND field(int id, const std::wstring& hint);
    HWND readout(int id, Surface surface);
    HWND log(int id);
    HWND button(int id, const std::wstring& text, Surface surface,
                ButtonKind kind = ButtonKind::Normal);
    // One choice of a group; the first one starts the group.
    HWND segment(int id, const std::wstring& text, Surface surface, bool first,
                 bool checked);

    void setRole(HWND label, Role role);
    void setKind(HWND button, ButtonKind kind);
    void setInvalid(HWND field, bool invalid);
    void refreshFrame(HWND field);

    // Layout, repeated from scratch whenever the size changes.
    void beginLayout() { cards_.clear(); }
    void addCard(const Box& box, Surface surface = Surface::Card);
    void place(HWND control, int x, int y, int width, int height);
    static void show(const std::vector<HWND>& controls, bool visible);

    void paint(Gdiplus::Graphics& graphics) const;
    HBRUSH colorControl(HDC dc, HWND control) const;
    LRESULT drawButton(const NMCUSTOMDRAW& draw) const;

private:
    enum class Kind { Label, Field, Readout, Log, Button, Segment };
    struct Control {
        Kind kind;
        Surface surface;
        Role role = Role::Body;
        ButtonKind button = ButtonKind::Normal;
        bool invalid = false;
        RECT frame{};
        std::wstring hint{};  // shown while a field is empty
    };

    static LRESULT CALLBACK fieldProc(HWND window, UINT message, WPARAM wParam,
                                      LPARAM lParam, UINT_PTR id,
                                      DWORD_PTR data);
    void drawHint(HWND field) const;
    struct Card {
        RECT rect;
        Surface surface;
    };

    HWND create(const wchar_t* type, const std::wstring& text, DWORD style,
                int id, const Control& control);
    HFONT fontFor(const Control& control) const;
    COLORREF surfaceColor(Surface surface) const;
    HBRUSH surfaceBrush(Surface surface) const;
    void createFonts();
    void deleteFonts();
    void createBrushes();
    void deleteBrushes();
    void applyControlTheme(HWND handle, const Control& control) const;

    HWND window_ = nullptr;
    UINT dpi_ = 96;
    Theme theme_{};
    std::unordered_map<HWND, Control> controls_;
    std::vector<Card> cards_;
    HFONT title_ = nullptr;
    HFONT heading_ = nullptr;
    HFONT body_ = nullptr;
    HFONT bodyBold_ = nullptr;
    HFONT value_ = nullptr;
    int valueHeight_ = 16;
    HBRUSH backgroundBrush_ = nullptr;
    HBRUSH cardBrush_ = nullptr;
    HBRUSH resultBrush_ = nullptr;
    HBRUSH fieldBrush_ = nullptr;
};
