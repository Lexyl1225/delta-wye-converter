#pragma once

#include "solution_view.h"
#include "solver.h"
#include "ui.h"

#include <array>
#include <string>
#include <vector>

// Complex number calculator: operands, operations, result and solution.
class CalculatorPanel {
public:
    static constexpr int kFirstId = 300;
    static constexpr int kLastId = 399;
    static constexpr std::size_t kOperationCount = 12;

    void create(Ui& ui, const NumberFormat& format);
    void show(bool visible);
    void layout(const Box& box);
    void command(int id, int notification);
    void compute() { run(operation_); }  // repeats the last operation
    void setFormat(const NumberFormat& format);
    HWND firstField() const { return rows_[0].quick; }

private:
    // One value, entered as text or as two parts. The two stay in step.
    struct Row {
        HWND name = nullptr;
        HWND quick = nullptr;
        std::array<HWND, 2> partNames{};
        std::array<HWND, 2> parts{};
        HWND preview = nullptr;
        ParsedComplex value;
        bool valid = false;
    };

    void quickChanged(Row& row);
    void partsChanged(Row& row);
    void fillParts(Row& row);
    void showPreview(Row& row, const std::string& error);
    void setPolarParts(bool polar);
    bool readMore(std::vector<Operand>& operands, std::string& error) const;
    void validateMore();
    void run(std::size_t operation);
    void fail(const std::string& error, HWND field);
    void showResult();
    void clearResult();
    void useResult();
    void copyResult();
    void clear();

    Ui* ui_ = nullptr;
    NumberFormat format_;
    bool visible_ = true;
    bool updating_ = false;
    bool polarParts_ = false;
    std::size_t operation_ = 0;
    bool haveResult_ = false;
    std::string resultName_;
    std::string resultUnit_;
    Rectangular result_;

    HWND heading_ = nullptr;
    HWND rectButton_ = nullptr;
    HWND polarButton_ = nullptr;
    std::array<Row, 2> rows_;
    HWND moreName_ = nullptr;
    HWND more_ = nullptr;
    HWND exponentName_ = nullptr;
    HWND exponent_ = nullptr;
    HWND clear_ = nullptr;
    std::array<HWND, kOperationCount> operations_{};
    HWND status_ = nullptr;
    HWND use_ = nullptr;
    HWND copy_ = nullptr;
    std::array<HWND, 3> resultNames_{};
    std::array<HWND, 3> results_{};
    SolutionView solution_;
    std::vector<HWND> controls_;
};
