#include "converter_panel.h"

#include "win_text.h"

#include <cmath>

namespace {
enum Id {
    kToWye = ConverterPanel::kFirstId,
    kToDelta,
    kInput,  // three
    kCompute = kInput + 3,
    kClear,
    kRectResult,  // three
    kPolarResult = kRectResult + 3,  // three
    kSolution = kPolarResult + 3
};

const std::array<const char*, 3> kDeltaNames = {"Zab", "Zbc", "Zca"};
const std::array<const char*, 3> kWyeNames = {"Za", "Zb", "Zc"};

// Draws the Delta and Wye networks between buses A, B and C.
class DiagramPainter {
public:
    DiagramPainter(Gdiplus::Graphics& graphics, const Theme& theme, RECT area)
        : graphics_(graphics), theme_(theme) {
        const float width = static_cast<float>(area.right - area.left);
        const float height = static_cast<float>(area.bottom - area.top);
        // Leave room for the labels outside the triangle.
        size_ = std::min(height / 2.0f, width / 2.25f);
        const float x = static_cast<float>(area.left) + width / 2.0f;
        const float y = static_cast<float>(area.top) + height / 2.0f;
        a_ = {x, y - 0.8f * size_};
        b_ = {x + 0.8f * size_, y + 0.65f * size_};
        c_ = {x - 0.8f * size_, y + 0.65f * size_};
        n_ = {(a_.X + b_.X + c_.X) / 3.0f, (a_.Y + b_.Y + c_.Y) / 3.0f};
    }

    void draw() const {
        const Gdiplus::Color delta = toGdiplus(theme_.delta);
        const Gdiplus::Color wye = toGdiplus(theme_.wye);
        impedance(a_, b_, L"Zab", -0.2f, delta);
        impedance(b_, c_, L"Zbc", -0.17f, delta);
        impedance(c_, a_, L"Zca", -0.2f, delta);
        impedance(n_, a_, L"Za", 0.17f, wye);
        impedance(n_, b_, L"Zb", -0.17f, wye);
        impedance(n_, c_, L"Zc", 0.17f, wye);

        const Gdiplus::Color bus = toGdiplus(theme_.text);
        node(a_, bus);
        node(b_, bus);
        node(c_, bus);
        node(n_, wye);
        text(L"A", {a_.X, a_.Y - 0.12f * size_}, bus);
        text(L"B", {b_.X + 0.12f * size_, b_.Y}, bus);
        text(L"C", {c_.X - 0.12f * size_, c_.Y}, bus);
    }

private:
    using Point = Gdiplus::PointF;

    void text(const wchar_t* label, Point center, Gdiplus::Color color) const {
        const Gdiplus::FontFamily family(L"Segoe UI");
        const Gdiplus::Font font(&family, std::max(10.0f, 0.12f * size_),
                                 Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        const Gdiplus::SolidBrush brush(color);
        Gdiplus::StringFormat format;
        format.SetAlignment(Gdiplus::StringAlignmentCenter);
        format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        graphics_.DrawString(label, -1, &font, center, &format, &brush);
    }

    void node(Point center, Gdiplus::Color color) const {
        const float radius = 0.03f * size_;
        const Gdiplus::SolidBrush brush(color);
        graphics_.FillEllipse(&brush, center.X - radius, center.Y - radius,
                              2.0f * radius, 2.0f * radius);
    }

    // A wire with an impedance block halfway. A positive offset puts the label
    // on the right-hand side when travelling from -> to.
    void impedance(Point from, Point to, const wchar_t* label, float offset,
                   Gdiplus::Color color) const {
        const Gdiplus::Pen pen(color, std::max(1.5f, 0.018f * size_));
        graphics_.DrawLine(&pen, from, to);

        const float dx = to.X - from.X;
        const float dy = to.Y - from.Y;
        const float length = std::hypot(dx, dy);
        const float ux = dx / length;
        const float uy = dy / length;
        const float cx = (from.X + to.X) / 2.0f;
        const float cy = (from.Y + to.Y) / 2.0f;
        const auto at = [&](float along, float across) {
            along *= size_;
            across *= size_;
            return Point{cx + ux * along - uy * across,
                         cy + uy * along + ux * across};
        };
        const Point block[] = {at(-0.18f, -0.055f), at(0.18f, -0.055f),
                               at(0.18f, 0.055f), at(-0.18f, 0.055f)};
        const Gdiplus::SolidBrush brush(toGdiplus(theme_.card));
        graphics_.FillPolygon(&brush, block, 4);
        graphics_.DrawPolygon(&pen, block, 4);
        text(label, at(0.0f, offset), color);
    }

    Gdiplus::Graphics& graphics_;
    const Theme& theme_;
    float size_;
    Point a_, b_, c_, n_;
};
}

void ConverterPanel::create(Ui& ui, const NumberFormat& format) {
    ui_ = &ui;
    format_ = format;
    updating_ = true;

    heading_ = ui.label(L"Three-phase network", Role::Heading, Surface::Card);
    toWyeButton_ = ui.segment(kToWye, L"Delta → Wye", Surface::Card, true, true);
    toDeltaButton_ =
        ui.segment(kToDelta, L"Wye → Delta", Surface::Card, false, false);
    const std::array<const char*, 3> examples = {"3+4j", "5-2j", "6+1j"};
    for (std::size_t i = 0; i < 3; ++i) {
        inputNames_[i] = ui.label(L"", Role::Value, Surface::Card);
        inputs_[i] = ui.field(kInput + static_cast<int>(i), L"3+4j or 5∠30");
        setText(inputs_[i], examples[i]);
    }
    otherInputs_ = {"1+1j", "2+0j", "3+2j"};
    message_ = ui.label(L"", Role::Muted, Surface::Card);
    compute_ = ui.button(kCompute, L"&Compute", Surface::Card,
                         ButtonKind::Primary);
    clear_ = ui.button(kClear, L"Clear", Surface::Card);

    resultHeading_ = ui.label(L"", Role::Heading, Surface::Result);
    rectHeading_ = ui.label(L"Rectangular", Role::Muted, Surface::Result);
    polarHeading_ = ui.label(L"Polar", Role::Muted, Surface::Result);
    for (std::size_t i = 0; i < 3; ++i) {
        const int offset = static_cast<int>(i);
        resultNames_[i] = ui.label(L"", Role::Value, Surface::Result);
        rectResults_[i] = ui.readout(kRectResult + offset, Surface::Result);
        polarResults_[i] = ui.readout(kPolarResult + offset, Surface::Result);
    }
    solution_.create(ui, kSolution,
                     "Enter three impedances and press Compute.");

    controls_ = {heading_, toWyeButton_, toDeltaButton_, message_, compute_,
                 clear_, resultHeading_, rectHeading_, polarHeading_};
    for (const auto& group : {inputNames_, inputs_, resultNames_, rectResults_,
                              polarResults_}) {
        controls_.insert(controls_.end(), group.begin(), group.end());
    }
    solution_.collect(controls_);
    updating_ = false;
    clearResults();
    validate();
}

void ConverterPanel::show(bool visible) {
    visible_ = visible;
    Ui::show(controls_, visible);
}

void ConverterPanel::layout(const Box& box) {
    if (!visible_) return;
    const int pad = Ui::kPadding;
    const int left = box.x + pad;
    const int right = box.x + box.width - pad;

    // Extra height goes to the diagram until this card is as tall as the
    // calculator's, and then to the solution.
    const int spare = std::max(0, box.height - 608);
    const int inputHeight = 222 + std::min(58, spare / 2);
    ui_->addCard({box.x, box.y, box.width, inputHeight});
    ui_->place(heading_, left, box.y + 10, right - left - 212, 26);
    ui_->place(toWyeButton_, right - 204, box.y + 10, 100, 26);
    ui_->place(toDeltaButton_, right - 100, box.y + 10, 100, 26);

    const int inputWidth = std::max(230, (box.width - 2 * pad) / 2 - 10);
    int y = box.y + 48;
    for (std::size_t i = 0; i < 3; ++i) {
        ui_->place(inputNames_[i], left, y, 36, Ui::kRow);
        ui_->place(inputs_[i], left + 38, y, inputWidth - 38, Ui::kRow);
        y += Ui::kRow + 6;
    }
    ui_->place(message_, left, y - 3, inputWidth, 20);
    y += 20;
    ui_->place(compute_, left, y, 110, Ui::kRow);
    ui_->place(clear_, left + 116, y, 70, Ui::kRow);
    diagram_ = {left + inputWidth + 14, box.y + 42,
                right - left - inputWidth - 14, inputHeight - 50};

    y = box.y + inputHeight + Ui::kMargin;
    const int resultHeight = 126;
    ui_->addCard({box.x, y, box.width, resultHeight}, Surface::Result);
    const int column = (right - left - 40) / 2;
    ui_->place(resultHeading_, left, y + 8, right - left, 22);
    ui_->place(rectHeading_, left + 40, y + 29, column - 8, 20);
    ui_->place(polarHeading_, left + 40 + column, y + 29, column, 20);
    for (std::size_t i = 0; i < 3; ++i) {
        const int row = y + 49 + static_cast<int>(i) * 24;
        ui_->place(resultNames_[i], left, row, 38, 22);
        ui_->place(rectResults_[i], left + 40, row, column - 8, 22);
        ui_->place(polarResults_[i], left + 40 + column, row, column, 22);
    }

    y += resultHeight + Ui::kMargin;
    solution_.layout({box.x, y, box.width, box.y + box.height - y});
}

void ConverterPanel::paint(Gdiplus::Graphics& graphics) const {
    if (!visible_) return;
    const RECT area = {ui_->px(diagram_.x), ui_->px(diagram_.y),
                       ui_->px(diagram_.x + diagram_.width),
                       ui_->px(diagram_.y + diagram_.height)};
    DiagramPainter(graphics, ui_->theme(), area).draw();
}

void ConverterPanel::command(int id, int notification) {
    if (id >= kInput && id < kInput + 3) {
        if (notification == EN_CHANGE && !updating_) {
            updating_ = true;
            showAngleSymbol(inputs_[static_cast<std::size_t>(id - kInput)]);
            updating_ = false;
            clearResults();
            validate();
        }
        return;
    }
    if (notification != BN_CLICKED) return;
    switch (id) {
    case kToWye: setDirection(true); break;
    case kToDelta: setDirection(false); break;
    case kCompute: compute(); break;
    case kClear: clear(); break;
    default: solution_.command(id); break;
    }
}

void ConverterPanel::setDirection(bool toWye) {
    if (toWye == toWye_) return;
    toWye_ = toWye;
    updating_ = true;
    for (std::size_t i = 0; i < 3; ++i) {
        const std::string current = getText(inputs_[i]);
        setText(inputs_[i], otherInputs_[i]);
        otherInputs_[i] = current;
    }
    updating_ = false;
    clearResults();
    validate();
}

void ConverterPanel::clear() {
    updating_ = true;
    for (HWND input : inputs_) setText(input, "");
    updating_ = false;
    clearResults();
    validate();
    SetFocus(inputs_[0]);
}

void ConverterPanel::validate() {
    const auto& names = toWye_ ? kDeltaNames : kWyeNames;
    invalidIndex_ = -1;
    std::string message = "Ready. Press Enter to compute.";
    Role role = Role::Muted;
    for (std::size_t i = 0; i < 3; ++i) {
        ParsedComplex parsed;
        std::string error;
        const std::string text = getText(inputs_[i]);
        const bool valid = parseComplex(text, format_.angle, parsed, error);
        // An empty field is unfinished rather than wrong.
        ui_->setInvalid(inputs_[i], !valid && !text.empty());
        if (valid) {
            values_[i] = parsed.value;
        } else if (invalidIndex_ < 0) {
            invalidIndex_ = static_cast<int>(i);
            message = std::string(names[i]) + ": " + error;
            role = text.empty() ? Role::Muted : Role::Error;
        }
    }
    ui_->setRole(message_, role);
    setText(message_, message);
}

void ConverterPanel::compute() {
    validate();
    if (invalidIndex_ >= 0) {
        MessageBeep(MB_ICONWARNING);
        ui_->setRole(message_, Role::Error);
        SetFocus(inputs_[static_cast<std::size_t>(invalidIndex_)]);
        return;
    }
    const NetworkSolution solution = toWye_ ? solveDeltaToWye(values_, format_)
                                            : solveWyeToDelta(values_, format_);
    if (!solution.error.empty()) {
        MessageBeep(MB_ICONWARNING);
        clearResults();
        ui_->setRole(message_, Role::Error);
        setText(message_, solution.error);
        return;
    }
    results_ = solution.results;
    haveResults_ = true;
    showResults();
    solution_.append(solution.steps);
}

void ConverterPanel::clearResults() {
    haveResults_ = false;
    showResults();
}

void ConverterPanel::showResults() {
    const auto& inputNames = toWye_ ? kDeltaNames : kWyeNames;
    const auto& resultNames = toWye_ ? kWyeNames : kDeltaNames;
    setText(resultHeading_, toWye_ ? "Wye equivalent" : "Delta equivalent");
    for (std::size_t i = 0; i < 3; ++i) {
        setText(inputNames_[i], inputNames[i]);
        setText(resultNames_[i], resultNames[i]);
        setText(rectResults_[i],
                haveResults_ ? rectText(results_[i], format_, "Ω") : "—");
        setText(polarResults_[i],
                haveResults_ ? polarText(results_[i], format_, "Ω") : "—");
    }
}

void ConverterPanel::setFormat(const NumberFormat& format) {
    updating_ = true;
    for (std::size_t i = 0; i < 3; ++i) {
        setText(inputs_[i], changeAngleUnit(getText(inputs_[i]), format_.angle,
                                            format.angle));
        otherInputs_[i] =
            changeAngleUnit(otherInputs_[i], format_.angle, format.angle);
    }
    updating_ = false;
    format_ = format;
    validate();
    showResults();
}
