#pragma once

#include "ui.h"

#include <string>
#include <vector>

// The worked steps, newest last, with Copy, Save As, Print and Clear.
class SolutionView {
public:
    static constexpr int kIdCount = 5;  // control IDs used, from firstId

    void create(Ui& ui, int firstId, const std::string& hint);
    void layout(const Box& box);
    void append(const std::string& steps);
    bool command(int id);
    void collect(std::vector<HWND>& controls) const;

private:
    void save();
    void print();
    std::string text() const;

    Ui* ui_ = nullptr;
    int firstId_ = 0;
    bool empty_ = true;  // showing the hint
    std::string hint_;
    HWND heading_ = nullptr;
    HWND copy_ = nullptr;
    HWND save_ = nullptr;
    HWND print_ = nullptr;
    HWND clear_ = nullptr;
    HWND log_ = nullptr;
};
