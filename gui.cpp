#include "gui.h"

#include "calculator_panel.h"
#include "converter_panel.h"
#include "ui.h"

#include <dwmapi.h>

namespace {
constexpr int kAppIcon = 101;  // icon resource, see app.rc

enum Id {
    kDegrees = 100, kRadians, kDecimal, kEngineering, kLightTheme, kDarkTheme,
    kShowConverter, kShowCalculator
};

// Sizes in 96-DPI units.
constexpr int kHeaderHeight = 50;
constexpr int kTabsHeight = 40;
constexpr int kSideBySideWidth = 1120;  // narrower windows use tabs
constexpr int kMinWidth = 680;
constexpr int kMinHeight = 640;

bool systemPrefersDark() {
    DWORD light = 1;
    DWORD size = sizeof(light);
    RegGetValueW(HKEY_CURRENT_USER,
                 L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size);
    return light == 0;
}

class MainWindow {
public:
    bool open();

private:
    static LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam,
                                       LPARAM lParam);
    LRESULT handle(UINT message, WPARAM wParam, LPARAM lParam);
    void create();
    void layout();
    void paint();
    void command(int id, int notification);
    void enterPressed();
    void setDark(bool dark);
    void setFormat(AngleUnit angle, Notation notation);
    void showTab(bool converter);

    HWND window_ = nullptr;
    HWND lastFocus_ = nullptr;
    Ui ui_;
    NumberFormat format_;
    ConverterPanel converter_;
    CalculatorPanel calculator_;
    bool ready_ = false;
    bool sideBySide_ = true;
    bool converterTab_ = true;

    HWND title_ = nullptr;
    HWND degrees_ = nullptr;
    HWND radians_ = nullptr;
    HWND decimal_ = nullptr;
    HWND engineering_ = nullptr;
    HWND light_ = nullptr;
    HWND dark_ = nullptr;
    HWND converterButton_ = nullptr;
    HWND calculatorButton_ = nullptr;
};

bool MainWindow::open() {
    HINSTANCE instance = GetModuleHandleW(nullptr);
    const auto loadIcon = [&](int widthMetric, int heightMetric) {
        return static_cast<HICON>(LoadImageW(
            instance, MAKEINTRESOURCEW(kAppIcon), IMAGE_ICON,
            GetSystemMetrics(widthMetric), GetSystemMetrics(heightMetric),
            LR_DEFAULTCOLOR));
    };
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = L"DeltaWyeConverterCpp";
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hIcon = loadIcon(SM_CXICON, SM_CYICON);
    windowClass.hIconSm = loadIcon(SM_CXSMICON, SM_CYSMICON);
    if (!RegisterClassExW(&windowClass)) return false;

    // Fit the monitor the window will open on.
    POINT origin{};
    MONITORINFO monitor{};
    monitor.cbSize = sizeof(monitor);
    GetMonitorInfoW(MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY), &monitor);
    const RECT& work = monitor.rcWork;
    const int dpi = static_cast<int>(GetDpiForSystem());
    const int width = std::min<int>(MulDiv(1360, dpi, 96), work.right - work.left);
    const int height = std::min<int>(MulDiv(900, dpi, 96), work.bottom - work.top);
    CreateWindowExW(0, windowClass.lpszClassName,
                    L"Delta-Wye Converter and Complex Calculator",
                    WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                    (work.left + work.right - width) / 2,
                    (work.top + work.bottom - height) / 2, width, height,
                    nullptr, nullptr, instance, this);
    if (!window_) return false;
    ShowWindow(window_, SW_SHOW);
    UpdateWindow(window_);
    return true;
}

LRESULT CALLBACK MainWindow::windowProc(HWND window, UINT message,
                                        WPARAM wParam, LPARAM lParam) {
    if (message == WM_NCCREATE) {
        const auto* data = reinterpret_cast<CREATESTRUCTW*>(lParam);
        auto* created = static_cast<MainWindow*>(data->lpCreateParams);
        created->window_ = window;
        SetWindowLongPtrW(window, GWLP_USERDATA,
                          reinterpret_cast<LONG_PTR>(created));
    }
    auto* self = reinterpret_cast<MainWindow*>(
        GetWindowLongPtrW(window, GWLP_USERDATA));
    return self ? self->handle(message, wParam, lParam)
                : DefWindowProcW(window, message, wParam, lParam);
}

LRESULT MainWindow::handle(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        create();
        return 0;
    case WM_SIZE:
        if (wParam != SIZE_MINIMIZED) layout();
        return 0;
    case WM_GETMINMAXINFO: {
        const UINT dpi = GetDpiForWindow(window_);
        RECT rect = {0, 0, MulDiv(kMinWidth, static_cast<int>(dpi), 96),
                     MulDiv(kMinHeight, static_cast<int>(dpi), 96)};
        AdjustWindowRectExForDpi(&rect, WS_OVERLAPPEDWINDOW, FALSE, 0, dpi);
        auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
        info->ptMinTrackSize = {rect.right - rect.left, rect.bottom - rect.top};
        return 0;
    }
    case WM_DPICHANGED: {
        ui_.setDpi(HIWORD(wParam));
        const auto* rect = reinterpret_cast<RECT*>(lParam);
        SetWindowPos(window_, nullptr, rect->left, rect->top,
                     rect->right - rect->left, rect->bottom - rect->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        layout();
        return 0;
    }
    case WM_ACTIVATE:
        // Remember the field in use while another window is active.
        if (LOWORD(wParam) == WA_INACTIVE) {
            const HWND focus = GetFocus();
            if (focus && IsChild(window_, focus)) lastFocus_ = focus;
        }
        return DefWindowProcW(window_, message, wParam, lParam);
    case WM_SETFOCUS:
        if (lastFocus_) SetFocus(lastFocus_);
        return 0;
    case WM_COMMAND:
        if (ready_) command(LOWORD(wParam), HIWORD(wParam));
        return 0;
    case WM_NOTIFY: {
        const auto* header = reinterpret_cast<NMHDR*>(lParam);
        if (header->code == static_cast<UINT>(NM_CUSTOMDRAW)) {
            return ui_.drawButton(*reinterpret_cast<NMCUSTOMDRAW*>(lParam));
        }
        return 0;
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
        return reinterpret_cast<LRESULT>(ui_.colorControl(
            reinterpret_cast<HDC>(wParam), reinterpret_cast<HWND>(lParam)));
    case WM_ERASEBKGND:
        return 1;  // paint() covers everything
    case WM_PAINT:
        paint();
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(window_, message, wParam, lParam);
    }
}

void MainWindow::create() {
    ui_.attach(window_);
    ui_.setDpi(GetDpiForWindow(window_));
    const bool dark = systemPrefersDark();

    const Surface surface = Surface::Background;
    title_ = ui_.label(L"Delta-Wye Converter", Role::Title, surface);
    converterButton_ = ui_.segment(kShowConverter, L"Delta-Wye converter",
                                   surface, true, true);
    calculatorButton_ = ui_.segment(kShowCalculator, L"Complex calculator",
                                    surface, false, false);
    degrees_ = ui_.segment(kDegrees, L"Degrees", surface, true, true);
    radians_ = ui_.segment(kRadians, L"Radians", surface, false, false);
    decimal_ = ui_.segment(kDecimal, L"Decimal", surface, true, true);
    engineering_ = ui_.segment(kEngineering, L"Engineering", surface, false,
                               false);
    light_ = ui_.segment(kLightTheme, L"Light", surface, true, !dark);
    dark_ = ui_.segment(kDarkTheme, L"Dark", surface, false, dark);
    converter_.create(ui_, format_);
    calculator_.create(ui_, format_);
    setDark(dark);
    ready_ = true;
    layout();
    SetFocus(converter_.firstField());
}

void MainWindow::layout() {
    if (!ready_) return;
    RECT client;
    GetClientRect(window_, &client);
    const int width = ui_.dip(client.right);
    const int height = ui_.dip(client.bottom);
    const int margin = Ui::kMargin;

    const bool sideBySide = width >= kSideBySideWidth;
    if (sideBySide != sideBySide_) {
        sideBySide_ = sideBySide;
        showTab(converterTab_);
    }
    Ui::show({converterButton_, calculatorButton_}, !sideBySide_);

    ui_.beginLayout();
    int x = width - margin;
    const auto placePair = [&](HWND first, int firstWidth, HWND second,
                               int secondWidth) {
        x -= secondWidth;
        ui_.place(second, x, 12, secondWidth, 26);
        x -= firstWidth + 4;
        ui_.place(first, x, 12, firstWidth, 26);
        x -= 16;
    };
    placePair(light_, 48, dark_, 48);
    placePair(decimal_, 62, engineering_, 86);
    placePair(degrees_, 64, radians_, 62);
    ui_.place(title_, margin + 2, 10, x - margin, 30);

    int top = kHeaderHeight;
    if (!sideBySide_) {
        ui_.place(converterButton_, margin, top, 160, 28);
        ui_.place(calculatorButton_, margin + 164, top, 160, 28);
        top += kTabsHeight;
    }
    const int panelHeight = height - top - margin;
    if (sideBySide_) {
        const int panelWidth = (width - 3 * margin) / 2;
        converter_.layout({margin, top, panelWidth, panelHeight});
        calculator_.layout({2 * margin + panelWidth, top, panelWidth,
                            panelHeight});
    } else {
        const Box box = {margin, top, width - 2 * margin, panelHeight};
        converter_.layout(box);
        calculator_.layout(box);
    }
    RedrawWindow(window_, nullptr, nullptr,
                 RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_NOERASE);
}

void MainWindow::showTab(bool converter) {
    converterTab_ = converter;
    converter_.show(sideBySide_ || converter);
    calculator_.show(sideBySide_ || !converter);
}

void MainWindow::paint() {
    PAINTSTRUCT paint;
    HDC target = BeginPaint(window_, &paint);
    RECT client;
    GetClientRect(window_, &client);

    // Draw off screen first so that resizing does not flicker.
    HDC dc = CreateCompatibleDC(target);
    HBITMAP bitmap = CreateCompatibleBitmap(target, std::max(1L, client.right),
                                            std::max(1L, client.bottom));
    HGDIOBJ old = SelectObject(dc, bitmap);
    {
        Gdiplus::Graphics graphics(dc);
        graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        graphics.SetTextRenderingHint(
            Gdiplus::TextRenderingHintAntiAliasGridFit);
        graphics.Clear(toGdiplus(ui_.theme().background));
        ui_.paint(graphics);
        converter_.paint(graphics);
    }
    BitBlt(target, 0, 0, client.right, client.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, old);
    DeleteObject(bitmap);
    DeleteDC(dc);
    EndPaint(window_, &paint);
}

void MainWindow::command(int id, int notification) {
    if (id == IDOK) {
        enterPressed();
        return;
    }
    if (notification == EN_SETFOCUS || notification == EN_KILLFOCUS) {
        ui_.refreshFrame(GetDlgItem(window_, id));
        return;
    }
    if (id >= ConverterPanel::kFirstId && id <= ConverterPanel::kLastId) {
        converter_.command(id, notification);
        return;
    }
    if (id >= CalculatorPanel::kFirstId && id <= CalculatorPanel::kLastId) {
        calculator_.command(id, notification);
        return;
    }
    if (notification != BN_CLICKED) return;
    switch (id) {
    case kDegrees: setFormat(AngleUnit::Degrees, format_.notation); break;
    case kRadians: setFormat(AngleUnit::Radians, format_.notation); break;
    case kDecimal: setFormat(format_.angle, Notation::Decimal); break;
    case kEngineering: setFormat(format_.angle, Notation::Engineering); break;
    case kLightTheme: setDark(false); break;
    case kDarkTheme: setDark(true); break;
    case kShowConverter:
    case kShowCalculator:
        showTab(id == kShowConverter);
        layout();
        break;
    }
}

// Enter presses the focused button, or computes in the focused panel.
void MainWindow::enterPressed() {
    const HWND focus = GetFocus();
    if (!focus) return;
    if (SendMessageW(focus, WM_GETDLGCODE, 0, 0) & DLGC_BUTTON) {
        SendMessageW(focus, BM_CLICK, 0, 0);
        return;
    }
    const int id = GetDlgCtrlID(focus);
    if (id >= ConverterPanel::kFirstId && id <= ConverterPanel::kLastId) {
        converter_.compute();
    } else if (id >= CalculatorPanel::kFirstId &&
               id <= CalculatorPanel::kLastId) {
        calculator_.compute();
    }
}

void MainWindow::setDark(bool dark) {
    ui_.setDark(dark);
    const BOOL value = dark;
    constexpr DWORD kUseImmersiveDarkMode = 20;  // dark title bar
    DwmSetWindowAttribute(window_, kUseImmersiveDarkMode, &value, sizeof(value));
    RedrawWindow(window_, nullptr, nullptr,
                 RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

void MainWindow::setFormat(AngleUnit angle, Notation notation) {
    if (angle == format_.angle && notation == format_.notation) return;
    format_.angle = angle;
    format_.notation = notation;
    converter_.setFormat(format_);
    calculator_.setFormat(format_);
}
}

int runGui() {
    INITCOMMONCONTROLSEX controls = {sizeof(controls), ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);
    Gdiplus::GdiplusStartupInput startup;
    ULONG_PTR token = 0;
    if (Gdiplus::GdiplusStartup(&token, &startup, nullptr) != Gdiplus::Ok) {
        return 1;
    }

    int result = 1;
    {
        MainWindow window;
        if (window.open()) {
            MSG message;
            while (GetMessageW(&message, nullptr, 0, 0) > 0) {
                const HWND root = GetAncestor(message.hwnd, GA_ROOT);
                if (root && IsDialogMessageW(root, &message)) continue;
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
            result = static_cast<int>(message.wParam);
        }
    }
    Gdiplus::GdiplusShutdown(token);
    return result;
}
