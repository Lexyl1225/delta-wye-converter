#pragma once

#include "solution_view.h"
#include "solver.h"
#include "ui.h"

#include <array>
#include <string>
#include <vector>

// Delta-Wye conversion: inputs, circuit diagram, results and solution.
class ConverterPanel {
public:
    static constexpr int kFirstId = 200;
    static constexpr int kLastId = 299;

    void create(Ui& ui, const NumberFormat& format);
    void show(bool visible);
    void layout(const Box& box);
    void paint(Gdiplus::Graphics& graphics) const;
    void command(int id, int notification);
    void compute();
    void setFormat(const NumberFormat& format);
    HWND firstField() const { return inputs_[0]; }

private:
    void setDirection(bool toWye);
    void clear();
    void validate();
    void showResults();
    void clearResults();

    Ui* ui_ = nullptr;
    NumberFormat format_;
    bool toWye_ = true;
    bool visible_ = true;
    bool updating_ = false;
    int invalidIndex_ = -1;  // first input that cannot be used, or -1
    bool haveResults_ = false;
    std::array<Rectangular, 3> values_;
    std::array<Rectangular, 3> results_;
    std::array<std::string, 3> otherInputs_;  // kept for the other direction
    Box diagram_{};

    HWND heading_ = nullptr;
    HWND toWyeButton_ = nullptr;
    HWND toDeltaButton_ = nullptr;
    std::array<HWND, 3> inputNames_{};
    std::array<HWND, 3> inputs_{};
    HWND message_ = nullptr;
    HWND compute_ = nullptr;
    HWND clear_ = nullptr;
    HWND resultHeading_ = nullptr;
    HWND rectHeading_ = nullptr;
    HWND polarHeading_ = nullptr;
    std::array<HWND, 3> resultNames_{};
    std::array<HWND, 3> rectResults_{};
    std::array<HWND, 3> polarResults_{};
    SolutionView solution_;
    std::vector<HWND> controls_;
};
