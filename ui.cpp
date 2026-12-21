#include "ui.h"

#include <uxtheme.h>

namespace {
const Theme kLight = {
    false,
    RGB(240, 243, 247), RGB(255, 255, 255), RGB(235, 243, 253),
    RGB(255, 255, 255), RGB(213, 219, 227), RGB(133, 145, 160),
    RGB(24, 33, 45), RGB(84, 97, 113), RGB(11, 94, 189),
    RGB(255, 255, 255), RGB(230, 237, 246), RGB(179, 38, 30),
    RGB(190, 72, 18), RGB(11, 94, 189)};

const Theme kDark = {
    true,
    RGB(17, 21, 27), RGB(27, 33, 41), RGB(24, 41, 61),
    RGB(18, 23, 30), RGB(48, 57, 68), RGB(107, 120, 135),
    RGB(231, 235, 241), RGB(163, 174, 187), RGB(92, 168, 247),
    RGB(9, 20, 34), RGB(42, 52, 64), RGB(255, 140, 130),
    RGB(255, 145, 98), RGB(92, 168, 247)};

HFONT makeFont(int height, int weight, const wchar_t* face) {
    return CreateFontW(-height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH, face);
}

void roundedRect(Gdiplus::Graphics& graphics, const RECT& rect, int radius,
                 const Gdiplus::Color& fill, const Gdiplus::Color& line,
                 float lineWidth) {
    const float inset = lineWidth / 2.0f;
    const float left = static_cast<float>(rect.left) + inset;
    const float top = static_cast<float>(rect.top) + inset;
    const float right = static_cast<float>(rect.right) - inset;
    const float bottom = static_cast<float>(rect.bottom) - inset;
    const float d = static_cast<float>(radius) * 2.0f;
    Gdiplus::GraphicsPath path;
    path.AddArc(left, top, d, d, 180.0f, 90.0f);
    path.AddArc(right - d, top, d, d, 270.0f, 90.0f);
    path.AddArc(right - d, bottom - d, d, d, 0.0f, 90.0f);
    path.AddArc(left, bottom - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
    Gdiplus::SolidBrush brush(fill);
    Gdiplus::Pen pen(line, lineWidth);
    graphics.FillPath(&brush, &path);
    graphics.DrawPath(&pen, &path);
}

// A multi-line edit keeps Tab for itself and selects everything on focus. The
// solution log is read-only, so hand Tab back and leave the view alone.
LRESULT CALLBACK logProc(HWND window, UINT message, WPARAM wParam,
                         LPARAM lParam, UINT_PTR id, DWORD_PTR) {
    switch (message) {
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS;
    case WM_KEYDOWN:
        if (wParam == 'A' && GetKeyState(VK_CONTROL) < 0) {
            SendMessageW(window, EM_SETSEL, 0, -1);
            return 0;
        }
        break;
    case WM_NCDESTROY:
        RemoveWindowSubclass(window, logProc, id);
        break;
    }
    return DefSubclassProc(window, message, wParam, lParam);
}
}

Gdiplus::Color toGdiplus(COLORREF color) {
    return Gdiplus::Color(GetRValue(color), GetGValue(color), GetBValue(color));
}

Ui::~Ui() {
    deleteFonts();
    deleteBrushes();
}

void Ui::attach(HWND window) {
    window_ = window;
    theme_ = kLight;
    createFonts();
    createBrushes();
}

void Ui::createFonts() {
    title_ = makeFont(px(18), FW_SEMIBOLD, L"Segoe UI");
    heading_ = makeFont(px(15), FW_SEMIBOLD, L"Segoe UI");
    // Segoe UI Symbol matches Segoe UI but also has the angle symbol.
    body_ = makeFont(px(13), FW_NORMAL, L"Segoe UI Symbol");
    bodyBold_ = makeFont(px(13), FW_SEMIBOLD, L"Segoe UI");
    value_ = makeFont(px(15), FW_NORMAL, L"Segoe UI Symbol");

    HDC dc = GetDC(window_);
    HGDIOBJ old = SelectObject(dc, value_);
    TEXTMETRICW metrics{};
    GetTextMetricsW(dc, &metrics);
    valueHeight_ = metrics.tmHeight;
    SelectObject(dc, old);
    ReleaseDC(window_, dc);
}

void Ui::deleteFonts() {
    for (HFONT font : {title_, heading_, body_, bodyBold_, value_}) {
        if (font) DeleteObject(font);
    }
}

void Ui::createBrushes() {
    backgroundBrush_ = CreateSolidBrush(theme_.background);
    cardBrush_ = CreateSolidBrush(theme_.card);
    resultBrush_ = CreateSolidBrush(theme_.result);
    fieldBrush_ = CreateSolidBrush(theme_.field);
}

void Ui::deleteBrushes() {
    for (HBRUSH brush :
         {backgroundBrush_, cardBrush_, resultBrush_, fieldBrush_}) {
        if (brush) DeleteObject(brush);
    }
}

void Ui::setDpi(UINT dpi) {
    dpi_ = dpi;
    const HFONT old[] = {title_, heading_, body_, bodyBold_, value_};
    createFonts();
    for (const auto& [handle, control] : controls_) {
        SendMessageW(handle, WM_SETFONT,
                     reinterpret_cast<WPARAM>(fontFor(control)), FALSE);
    }
    for (HFONT font : old) {
        if (font) DeleteObject(font);
    }
}

void Ui::setDark(bool dark) {
    theme_ = dark ? kDark : kLight;
    deleteBrushes();
    createBrushes();
    for (const auto& [handle, control] : controls_) {
        applyControlTheme(handle, control);
    }
}

void Ui::applyControlTheme(HWND handle, const Control& control) const {
    if (control.kind == Kind::Log) {
        SetWindowTheme(handle, theme_.dark ? L"DarkMode_Explorer" : L"Explorer",
                       nullptr);
    }
}

HFONT Ui::fontFor(const Control& control) const {
    switch (control.kind) {
    case Kind::Field:
    case Kind::Readout:
    case Kind::Log:
        return value_;
    case Kind::Button:
    case Kind::Segment:
        return body_;
    case Kind::Label:
        break;
    }
    switch (control.role) {
    case Role::Title: return title_;
    case Role::Heading: return heading_;
    case Role::Value: return bodyBold_;
    default: return body_;
    }
}

HWND Ui::create(const wchar_t* type, const std::wstring& text, DWORD style,
                int id, const Control& control) {
    HWND handle = CreateWindowExW(
        0, type, text.c_str(), WS_CHILD | WS_VISIBLE | style, 0, 0, 0, 0,
        window_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    controls_[handle] = control;
    SendMessageW(handle, WM_SETFONT, reinterpret_cast<WPARAM>(fontFor(control)),
                 FALSE);
    applyControlTheme(handle, control);
    return handle;
}

HWND Ui::label(const std::wstring& text, Role role, Surface surface,
               DWORD alignment) {
    Control control{Kind::Label, surface};
    control.role = role;
    return create(L"STATIC", text,
                  WS_GROUP | SS_NOPREFIX | SS_CENTERIMAGE | SS_ENDELLIPSIS |
                      alignment,
                  0, control);
}

HWND Ui::field(int id, const std::wstring& hint) {
    Control control{Kind::Field, Surface::Card};
    control.hint = hint;
    HWND handle = create(L"EDIT", L"", WS_GROUP | WS_TABSTOP | ES_AUTOHSCROLL,
                         id, control);
    SendMessageW(handle, EM_SETLIMITTEXT, 1000, 0);
    SetWindowSubclass(handle, fieldProc, 1, reinterpret_cast<DWORD_PTR>(this));
    return handle;
}

// Draws the hint itself because the system's cue text ignores the theme and is
// too faint on a dark field.
LRESULT CALLBACK Ui::fieldProc(HWND window, UINT message, WPARAM wParam,
                               LPARAM lParam, UINT_PTR id, DWORD_PTR data) {
    switch (message) {
    case WM_PAINT: {
        const LRESULT result = DefSubclassProc(window, message, wParam, lParam);
        reinterpret_cast<const Ui*>(data)->drawHint(window);
        return result;
    }
    case WM_CHAR:
    case WM_KEYDOWN:
    case WM_SETTEXT:
    case WM_PASTE:
    case WM_CUT:
    case WM_CLEAR:
    case WM_UNDO:
    case EM_UNDO:
    case EM_REPLACESEL: {
        const bool wasEmpty = GetWindowTextLengthW(window) == 0;
        const LRESULT result = DefSubclassProc(window, message, wParam, lParam);
        if (wasEmpty != (GetWindowTextLengthW(window) == 0)) {
            InvalidateRect(window, nullptr, TRUE);
        }
        return result;
    }
    case WM_NCDESTROY:
        RemoveWindowSubclass(window, fieldProc, id);
        break;
    }
    return DefSubclassProc(window, message, wParam, lParam);
}

void Ui::drawHint(HWND field) const {
    const auto found = controls_.find(field);
    if (found == controls_.end() || found->second.hint.empty() ||
        GetWindowTextLengthW(field) != 0) {
        return;
    }
    RECT rect;
    GetClientRect(field, &rect);
    rect.left += px(3);
    HideCaret(field);
    HDC dc = GetDC(field);
    HGDIOBJ old = SelectObject(dc, value_);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, theme_.muted);
    DrawTextW(dc, found->second.hint.c_str(), -1, &rect,
              DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, old);
    ReleaseDC(field, dc);
    ShowCaret(field);
}

HWND Ui::readout(int id, Surface surface) {
    return create(L"EDIT", L"",
                  WS_GROUP | WS_TABSTOP | ES_AUTOHSCROLL | ES_READONLY, id,
                  Control{Kind::Readout, surface});
}

HWND Ui::log(int id) {
    HWND handle = create(L"EDIT", L"",
                         WS_GROUP | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE |
                             ES_AUTOVSCROLL | ES_READONLY,
                         id, Control{Kind::Log, Surface::Card});
    SendMessageW(handle, EM_SETLIMITTEXT, 0, 0);
    SetWindowSubclass(handle, logProc, 1, 0);
    return handle;
}

HWND Ui::button(int id, const std::wstring& text, Surface surface,
                ButtonKind kind) {
    Control control{Kind::Button, surface};
    control.button = kind;
    return create(L"BUTTON", text, WS_GROUP | WS_TABSTOP | BS_PUSHBUTTON, id,
                  control);
}

HWND Ui::segment(int id, const std::wstring& text, Surface surface, bool first,
                 bool checked) {
    DWORD style = BS_AUTORADIOBUTTON | BS_PUSHLIKE;
    if (first) style |= WS_GROUP;
    if (checked) style |= WS_TABSTOP;
    HWND handle = create(L"BUTTON", text, style, id,
                         Control{Kind::Segment, surface});
    SendMessageW(handle, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
    return handle;
}

void Ui::setRole(HWND label, Role role) {
    Control& control = controls_.at(label);
    if (control.role == role) return;
    control.role = role;
    InvalidateRect(label, nullptr, TRUE);
}

void Ui::setKind(HWND button, ButtonKind kind) {
    Control& control = controls_.at(button);
    if (control.button == kind) return;
    control.button = kind;
    InvalidateRect(button, nullptr, TRUE);
}

void Ui::setInvalid(HWND field, bool invalid) {
    Control& control = controls_.at(field);
    if (control.invalid == invalid) return;
    control.invalid = invalid;
    refreshFrame(field);
}

void Ui::refreshFrame(HWND field) {
    const auto found = controls_.find(field);
    if (found != controls_.end()) {
        InvalidateRect(window_, &found->second.frame, FALSE);
    }
}

void Ui::addCard(const Box& box, Surface surface) {
    cards_.push_back({{px(box.x), px(box.y), px(box.x + box.width),
                       px(box.y + box.height)}, surface});
}

void Ui::place(HWND handle, int x, int y, int width, int height) {
    Control& control = controls_.at(handle);
    RECT rect = {px(x), px(y), px(x + width), px(y + height)};
    if (control.kind == Kind::Field || control.kind == Kind::Log) {
        control.frame = rect;
        InflateRect(&rect, -px(8), -px(6));
        if (control.kind == Kind::Log) rect.right += px(6);  // scroll bar
    }
    if (control.kind == Kind::Field || control.kind == Kind::Readout) {
        // A single-line edit draws at its top, so center the control itself.
        const int middle = (rect.top + rect.bottom) / 2;
        rect.top = middle - valueHeight_ / 2;
        rect.bottom = rect.top + valueHeight_;
    }
    SetWindowPos(handle, nullptr, rect.left, rect.top,
                 std::max<int>(0, rect.right - rect.left),
                 std::max<int>(0, rect.bottom - rect.top),
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS);
}

void Ui::show(const std::vector<HWND>& controls, bool visible) {
    for (HWND control : controls) {
        ShowWindow(control, visible ? SW_SHOWNA : SW_HIDE);
    }
}

COLORREF Ui::surfaceColor(Surface surface) const {
    switch (surface) {
    case Surface::Card: return theme_.card;
    case Surface::Result: return theme_.result;
    default: return theme_.background;
    }
}

HBRUSH Ui::surfaceBrush(Surface surface) const {
    switch (surface) {
    case Surface::Card: return cardBrush_;
    case Surface::Result: return resultBrush_;
    default: return backgroundBrush_;
    }
}

void Ui::paint(Gdiplus::Graphics& graphics) const {
    for (const Card& card : cards_) {
        const bool result = card.surface == Surface::Result;
        roundedRect(graphics, card.rect, px(6),
                    toGdiplus(surfaceColor(card.surface)),
                    toGdiplus(result ? theme_.accent : theme_.border), 1.0f);
    }
    const HWND focus = GetFocus();
    for (const auto& [handle, control] : controls_) {
        if (control.kind != Kind::Field && control.kind != Kind::Log) continue;
        if (!IsWindowVisible(handle)) continue;
        const bool focused = handle == focus;
        COLORREF line = control.kind == Kind::Log ? theme_.border
                                                  : theme_.fieldBorder;
        if (focused) line = theme_.accent;
        if (control.invalid) line = theme_.error;
        roundedRect(graphics, control.frame, px(4), toGdiplus(theme_.field),
                    toGdiplus(line),
                    static_cast<float>(focused || control.invalid ? px(2) : 1));
    }
}

HBRUSH Ui::colorControl(HDC dc, HWND handle) const {
    const auto found = controls_.find(handle);
    if (found == controls_.end()) return backgroundBrush_;
    const Control& control = found->second;
    const bool field = control.kind == Kind::Field || control.kind == Kind::Log;

    COLORREF text = theme_.text;
    if (control.kind == Kind::Label) {
        if (control.role == Role::Muted) text = theme_.muted;
        if (control.role == Role::Error) text = theme_.error;
    }
    SetTextColor(dc, text);
    SetBkColor(dc, field ? theme_.field : surfaceColor(control.surface));
    return field ? fieldBrush_ : surfaceBrush(control.surface);
}

LRESULT Ui::drawButton(const NMCUSTOMDRAW& draw) const {
    const HWND handle = draw.hdr.hwndFrom;
    const auto found = controls_.find(handle);
    if (found == controls_.end() || draw.dwDrawStage != CDDS_PREPAINT) {
        return CDRF_DODEFAULT;
    }
    const Control& control = found->second;
    const bool filled =
        control.kind == Kind::Segment
            ? SendMessageW(handle, BM_GETCHECK, 0, 0) == BST_CHECKED
            : control.button == ButtonKind::Primary;
    const bool pressed = (draw.uItemState & CDIS_SELECTED) != 0;
    const bool hot = (draw.uItemState & CDIS_HOT) != 0;

    const bool disabled = (draw.uItemState & CDIS_DISABLED) != 0;

    COLORREF fill = filled ? theme_.accent : theme_.card;
    COLORREF line = filled ? theme_.accent : theme_.fieldBorder;
    if (disabled) line = theme_.border;
    if (!filled && (hot || pressed)) fill = theme_.hover;
    if (!filled && pressed) line = theme_.accent;
    if (filled && (hot || pressed)) line = theme_.text;

    RECT rect = draw.rc;
    FillRect(draw.hdc, &rect, surfaceBrush(control.surface));
    {
        Gdiplus::Graphics graphics(draw.hdc);
        graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        roundedRect(graphics, rect, px(4), toGdiplus(fill), toGdiplus(line),
                    1.0f);
        const LRESULT hidden = SendMessageW(handle, WM_QUERYUISTATE, 0, 0);
        if (GetFocus() == handle && !(hidden & UISF_HIDEFOCUS)) {
            RECT ring = rect;
            InflateRect(&ring, -px(2), -px(2));
            roundedRect(graphics, ring, px(3), toGdiplus(fill),
                        toGdiplus(filled ? theme_.onAccent : theme_.accent),
                        static_cast<float>(px(2)));
        }
    }

    wchar_t text[64];
    GetWindowTextW(handle, text, 64);
    UINT flags = DT_CENTER | DT_VCENTER | DT_SINGLELINE;
    if (SendMessageW(handle, WM_QUERYUISTATE, 0, 0) & UISF_HIDEACCEL) {
        flags |= DT_HIDEPREFIX;
    }
    HGDIOBJ old = SelectObject(draw.hdc, filled ? bodyBold_ : body_);
    SetBkMode(draw.hdc, TRANSPARENT);
    SetTextColor(draw.hdc, disabled ? theme_.fieldBorder
                           : filled ? theme_.onAccent : theme_.text);
    DrawTextW(draw.hdc, text, -1, &rect, flags);
    SelectObject(draw.hdc, old);
    return CDRF_SKIPDEFAULT;
}
