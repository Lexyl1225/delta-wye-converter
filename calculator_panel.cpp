#include "calculator_panel.h"

#include "win_text.h"

#include <cmath>

namespace {
enum Id {
    kRectParts = CalculatorPanel::kFirstId,
    kPolarParts,
    kQuick,  // two
    kPart = kQuick + 2,  // two for A, two for B
    kMore = kPart + 4,
    kExponent,
    kClear,
    kOperation,  // twelve
    kUse = kOperation + static_cast<int>(CalculatorPanel::kOperationCount),
    kCopy,
    kResult,  // three
    kSolution = kResult + 3
};

struct OperationInfo {
    Operation operation;
    const wchar_t* button;
    const char* name;
};

const std::array<OperationInfo, CalculatorPanel::kOperationCount> kOperations = {{
    {Operation::Add, L"A + B", "Sum"},
    {Operation::Subtract, L"A − B", "Difference"},
    {Operation::Multiply, L"A × B", "Product"},
    {Operation::Divide, L"A ÷ B", "Quotient"},
    {Operation::Series, L"Series Z", "Series impedance"},
    {Operation::Parallel, L"Parallel Z", "Parallel impedance"},
    {Operation::Convert, L"Rect ↔ Polar", "A converted"},
    {Operation::MagnitudeAngle, L"|A| and ∠A", "Magnitude and angle of A"},
    {Operation::Conjugate, L"Conjugate", "Conjugate of A"},
    {Operation::Reciprocal, L"1 / A", "Reciprocal of A"},
    {Operation::Power, L"Aⁿ", "A to the power n"},
    {Operation::Root, L"ⁿ√A", "Principal root of A"},
}};

std::vector<std::string> splitList(const std::string& text) {
    std::vector<std::string> items;
    std::string item;
    for (char ch : text + ";") {
        if (ch != ';' && ch != ',') {
            item += ch;
            continue;
        }
        if (item.find_first_not_of(" \t") != std::string::npos) {
            items.push_back(item);
        }
        item.clear();
    }
    return items;
}
}

void CalculatorPanel::create(Ui& ui, const NumberFormat& format) {
    ui_ = &ui;
    format_ = format;
    updating_ = true;

    heading_ = ui.label(L"Complex number calculator", Role::Heading,
                        Surface::Card);
    rectButton_ = ui.segment(kRectParts, L"Real / Imag", Surface::Card, true,
                             true);
    polarButton_ = ui.segment(kPolarParts, L"Mag / Angle", Surface::Card, false,
                              false);
    const std::array<const wchar_t*, 2> names = {L"A", L"B"};
    for (std::size_t i = 0; i < rows_.size(); ++i) {
        Row& row = rows_[i];
        const int offset = static_cast<int>(i);
        row.name = ui.label(names[i], Role::Value, Surface::Card);
        row.quick = ui.field(kQuick + offset, L"3+4j, 5∠30, 5e^(j30)");
        for (std::size_t part = 0; part < 2; ++part) {
            row.partNames[part] =
                ui.label(L"", Role::Muted, Surface::Card, SS_RIGHT);
            row.parts[part] = ui.field(
                kPart + 2 * offset + static_cast<int>(part), L"");
        }
        row.preview = ui.label(L"", Role::Muted, Surface::Card);
    }
    moreName_ = ui.label(L"More", Role::Value, Surface::Card);
    more_ = ui.field(kMore, L"Optional: C; D; E");
    exponentName_ = ui.label(L"n", Role::Muted, Surface::Card, SS_RIGHT);
    exponent_ = ui.field(kExponent, L"");
    clear_ = ui.button(kClear, L"Clear", Surface::Card);
    for (std::size_t i = 0; i < kOperationCount; ++i) {
        operations_[i] = ui.button(
            kOperation + static_cast<int>(i), kOperations[i].button,
            Surface::Card,
            i == operation_ ? ButtonKind::Primary : ButtonKind::Normal);
    }

    status_ = ui.label(L"", Role::Heading, Surface::Result);
    use_ = ui.button(kUse, L"Use as A", Surface::Result);
    copy_ = ui.button(kCopy, L"Copy", Surface::Result);
    const std::array<const wchar_t*, 3> forms = {L"Rectangular", L"Polar",
                                                 L"Exponential"};
    for (std::size_t i = 0; i < 3; ++i) {
        resultNames_[i] = ui.label(forms[i], Role::Muted, Surface::Result);
        results_[i] = ui.readout(kResult + static_cast<int>(i), Surface::Result);
    }
    solution_.create(ui, kSolution, "Enter values and choose an operation.");

    controls_ = {heading_, rectButton_, polarButton_, moreName_, more_,
                 exponentName_, exponent_, clear_, status_, use_, copy_};
    for (const Row& row : rows_) {
        controls_.insert(controls_.end(),
                         {row.name, row.quick, row.partNames[0],
                          row.partNames[1], row.parts[0], row.parts[1],
                          row.preview});
    }
    controls_.insert(controls_.end(), operations_.begin(), operations_.end());
    controls_.insert(controls_.end(), resultNames_.begin(), resultNames_.end());
    controls_.insert(controls_.end(), results_.begin(), results_.end());
    solution_.collect(controls_);

    setText(rows_[0].quick, "3+4j");
    setText(rows_[1].quick, "5∠30");
    setText(exponent_, "2");
    updating_ = false;
    polarParts_ = true;
    setPolarParts(false);
    for (Row& row : rows_) quickChanged(row);
}

void CalculatorPanel::show(bool visible) {
    visible_ = visible;
    Ui::show(controls_, visible);
}

void CalculatorPanel::layout(const Box& box) {
    if (!visible_) return;
    const int pad = Ui::kPadding;
    const int left = box.x + pad;
    const int right = box.x + box.width - pad;

    const int inputHeight = 280;
    ui_->addCard({box.x, box.y, box.width, inputHeight});
    ui_->place(heading_, left, box.y + 10, right - left - 212, 26);
    ui_->place(rectButton_, right - 204, box.y + 10, 100, 26);
    ui_->place(polarButton_, right - 100, box.y + 10, 100, 26);

    const int partWidth = 124;
    const int partNameWidth = 38;
    const int fieldLeft = left + 42;
    const int partsLeft = right - 2 * (partWidth + partNameWidth);
    int y = box.y + 48;
    for (Row& row : rows_) {
        ui_->place(row.name, left, y, 40, Ui::kRow);
        ui_->place(row.quick, fieldLeft, y, partsLeft - fieldLeft, Ui::kRow);
        for (int part = 0; part < 2; ++part) {
            const int x = partsLeft + part * (partWidth + partNameWidth);
            const std::size_t index = static_cast<std::size_t>(part);
            ui_->place(row.partNames[index], x, y, partNameWidth - 6, Ui::kRow);
            ui_->place(row.parts[index], x + partNameWidth, y, partWidth,
                       Ui::kRow);
        }
        ui_->place(row.preview, fieldLeft, y + Ui::kRow + 1, right - fieldLeft,
                   20);
        y += Ui::kRow + 25;
    }
    ui_->place(moreName_, left, y, 40, Ui::kRow);
    ui_->place(more_, fieldLeft, y, partsLeft - fieldLeft, Ui::kRow);
    ui_->place(exponentName_, partsLeft, y, partNameWidth - 6, Ui::kRow);
    ui_->place(exponent_, partsLeft + partNameWidth, y, partWidth, Ui::kRow);
    ui_->place(clear_, right - partWidth, y, partWidth, Ui::kRow);
    y += Ui::kRow + 12;

    const int columns = 6;
    const int gap = 6;
    const int span = right - left + gap;
    for (int i = 0; i < static_cast<int>(kOperationCount); ++i) {
        const int column = i % columns;
        const int x = left + span * column / columns;
        const int next = left + span * (column + 1) / columns;
        ui_->place(operations_[static_cast<std::size_t>(i)], x,
                   y + (i / columns) * (Ui::kRow + gap), next - x - gap,
                   Ui::kRow);
    }

    y = box.y + inputHeight + Ui::kMargin;
    const int resultHeight = 126;
    ui_->addCard({box.x, y, box.width, resultHeight}, Surface::Result);
    ui_->place(copy_, right - 58, y + 9, 58, 26);
    ui_->place(use_, right - 142, y + 9, 78, 26);
    ui_->place(status_, left, y + 9, right - left - 150, 26);
    for (std::size_t i = 0; i < 3; ++i) {
        const int row = y + 42 + static_cast<int>(i) * 24;
        ui_->place(resultNames_[i], left, row, 88, 22);
        ui_->place(results_[i], left + 92, row, right - left - 92, 22);
    }

    y += resultHeight + Ui::kMargin;
    solution_.layout({box.x, y, box.width, box.y + box.height - y});
}

void CalculatorPanel::command(int id, int notification) {
    if (notification == EN_CHANGE) {
        if (updating_) return;
        if (id >= kQuick && id < kQuick + 2) {
            quickChanged(rows_[static_cast<std::size_t>(id - kQuick)]);
        } else if (id >= kPart && id < kPart + 4) {
            partsChanged(rows_[static_cast<std::size_t>((id - kPart) / 2)]);
        } else if (id == kMore) {
            validateMore();
        } else if (id == kExponent) {
            double n = 0.0;
            const std::string text = getText(exponent_);
            ui_->setInvalid(exponent_, !text.empty() && !parseReal(text, n));
            clearResult();
        }
        return;
    }
    if (notification != BN_CLICKED) return;
    if (id >= kOperation && id < kUse) {
        run(static_cast<std::size_t>(id - kOperation));
        return;
    }
    switch (id) {
    case kRectParts: setPolarParts(false); break;
    case kPolarParts: setPolarParts(true); break;
    case kUse: useResult(); break;
    case kCopy: copyResult(); break;
    case kClear: clear(); break;
    default: solution_.command(id); break;
    }
}

void CalculatorPanel::quickChanged(Row& row) {
    updating_ = true;
    showAngleSymbol(row.quick);
    updating_ = false;
    std::string error;
    row.valid = parseComplex(getText(row.quick), format_.angle, row.value, error);
    fillParts(row);
    showPreview(row, error);
    clearResult();
}

void CalculatorPanel::partsChanged(Row& row) {
    std::array<double, 2> numbers{};
    std::string error;
    row.valid = true;
    for (std::size_t i = 0; i < 2; ++i) {
        const std::string text = getText(row.parts[i]);
        const bool valid = parseReal(text, numbers[i]);
        ui_->setInvalid(row.parts[i], !valid && !text.empty());
        row.valid = row.valid && valid;
    }
    std::string entry;
    if (row.valid) {
        entry = polarParts_
                    ? realEntry(numbers[0]) + "∠" + realEntry(numbers[1])
                    : rectEntry({numbers[0], numbers[1]});
        row.valid = parseComplex(entry, format_.angle, row.value, error);
        ui_->setInvalid(row.parts[0], !row.valid);
    } else {
        error = "Enter a number in both parts";
    }
    updating_ = true;
    setText(row.quick, row.valid ? entry : "");
    updating_ = false;
    showPreview(row, error);
    clearResult();
}

void CalculatorPanel::fillParts(Row& row) {
    updating_ = true;
    std::array<std::string, 2> text;
    if (row.valid && polarParts_) {
        text = {realEntry(std::abs(row.value.value)),
                angleEntry(std::arg(row.value.value), format_.angle)};
    } else if (row.valid) {
        text = {realEntry(row.value.value.real()),
                realEntry(row.value.value.imag())};
    }
    for (std::size_t i = 0; i < 2; ++i) {
        setText(row.parts[i], text[i]);
        ui_->setInvalid(row.parts[i], false);
    }
    updating_ = false;
}

void CalculatorPanel::showPreview(Row& row, const std::string& error) {
    const bool empty = getText(row.quick).empty() &&
                       getText(row.parts[0]).empty() &&
                       getText(row.parts[1]).empty();
    ui_->setInvalid(row.quick, !row.valid && !getText(row.quick).empty());
    ui_->setRole(row.preview, row.valid || empty ? Role::Muted : Role::Error);
    if (row.valid) {
        setText(row.preview, "= " + rectText(row.value.value, format_) +
                                 "   =   " +
                                 polarText(row.value.value, format_));
    } else {
        setText(row.preview, empty ? "Type < for ∠" : error);
    }
}

void CalculatorPanel::setPolarParts(bool polar) {
    if (polar == polarParts_) return;
    polarParts_ = polar;
    for (Row& row : rows_) {
        SetWindowTextW(row.partNames[0], polar ? L"Mag" : L"Re");
        SetWindowTextW(row.partNames[1], polar ? L"∠" : L"Im");
        fillParts(row);
        std::string error;
        ParsedComplex ignored;
        if (!row.valid) {
            parseComplex(getText(row.quick), format_.angle, ignored, error);
        }
        showPreview(row, error);
    }
}

bool CalculatorPanel::readMore(std::vector<Operand>& operands,
                               std::string& error) const {
    char name = 'C';
    for (const std::string& item : splitList(getText(more_))) {
        if (name > 'Z') {
            error = "Too many values";
            return false;
        }
        Operand operand;
        operand.name = std::string(1, name++);
        if (!parseComplex(item, format_.angle, operand.input, error)) {
            error = operand.name + ": " + error;
            return false;
        }
        operands.push_back(operand);
    }
    return true;
}

void CalculatorPanel::validateMore() {
    updating_ = true;
    showAngleSymbol(more_);
    updating_ = false;
    clearResult();
    std::vector<Operand> operands;
    std::string error;
    const bool valid = readMore(operands, error);
    ui_->setInvalid(more_, !valid);
    if (!valid) {
        ui_->setRole(status_, Role::Error);
        setText(status_, error);
    }
}

void CalculatorPanel::fail(const std::string& error, HWND field) {
    clearResult();
    MessageBeep(MB_ICONWARNING);
    ui_->setRole(status_, Role::Error);
    setText(status_, error);
    if (field) SetFocus(field);
}

void CalculatorPanel::run(std::size_t index) {
    ui_->setKind(operations_[operation_], ButtonKind::Normal);
    operation_ = index;
    ui_->setKind(operations_[operation_], ButtonKind::Primary);

    const OperationInfo& info = kOperations[index];
    const bool many = usesManyOperands(info.operation);
    std::vector<Operand> operands;
    for (std::size_t i = 0; i < (many ? 2u : 1u); ++i) {
        const std::string name = i == 0 ? "A" : "B";
        if (!rows_[i].valid) {
            fail("Enter a valid value for " + name, rows_[i].quick);
            return;
        }
        operands.push_back({name, rows_[i].value});
    }
    std::string error;
    if (many && !readMore(operands, error)) {
        fail(error, more_);
        return;
    }
    double n = 0.0;
    if (usesExponent(info.operation) && !parseReal(getText(exponent_), n)) {
        fail("Enter a number for n", exponent_);
        return;
    }

    const Solution solution = solve(info.operation, operands, n, format_);
    if (!solution.error.empty()) {
        fail(solution.error, nullptr);
        return;
    }
    result_ = solution.result;
    resultName_ = info.name;
    resultUnit_ = info.operation == Operation::Series ||
                          info.operation == Operation::Parallel
                      ? "Ω"
                      : "";
    haveResult_ = true;
    showResult();
    solution_.append(solution.steps);
}

void CalculatorPanel::clearResult() {
    haveResult_ = false;
    showResult();
}

void CalculatorPanel::showResult() {
    ui_->setRole(status_, Role::Heading);
    setText(status_, haveResult_ ? resultName_ : "Result");
    setText(results_[0],
            haveResult_ ? rectText(result_, format_, resultUnit_) : "—");
    setText(results_[1],
            haveResult_ ? polarText(result_, format_, resultUnit_) : "—");
    setText(results_[2],
            haveResult_ ? exponentialText(result_, format_) : "—");
    EnableWindow(use_, haveResult_);
    EnableWindow(copy_, haveResult_);
}

void CalculatorPanel::useResult() {
    if (!haveResult_) return;
    setText(rows_[0].quick, rectEntry(result_));
    SetFocus(rows_[0].quick);
}

void CalculatorPanel::copyResult() {
    if (!haveResult_) return;
    copyToClipboard(ui_->window(), getText(results_[0]) + "\r\n" +
                                       getText(results_[1]) + "\r\n" +
                                       getText(results_[2]));
}

void CalculatorPanel::clear() {
    updating_ = true;
    setText(more_, "");
    setText(exponent_, "2");
    ui_->setInvalid(more_, false);
    ui_->setInvalid(exponent_, false);
    for (Row& row : rows_) setText(row.quick, "");
    updating_ = false;
    for (Row& row : rows_) quickChanged(row);
    SetFocus(rows_[0].quick);
}

void CalculatorPanel::setFormat(const NumberFormat& format) {
    const AngleUnit from = format_.angle;
    updating_ = true;
    for (Row& row : rows_) {
        setText(row.quick,
                changeAngleUnit(getText(row.quick), from, format.angle));
    }
    if (from != format.angle) {
        std::string list;
        for (const std::string& item : splitList(getText(more_))) {
            if (!list.empty()) list += "; ";
            list += changeAngleUnit(item, from, format.angle);
        }
        setText(more_, list);
    }
    updating_ = false;
    format_ = format;
    for (Row& row : rows_) {
        std::string error;
        // Values typed into the parts leave the text empty while incomplete.
        if (getText(row.quick).empty() && !getText(row.parts[0]).empty()) {
            continue;
        }
        row.valid = parseComplex(getText(row.quick), format_.angle, row.value,
                                 error);
        fillParts(row);
        showPreview(row, error);
    }
    if (haveResult_) showResult();
}
