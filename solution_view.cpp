#include "solution_view.h"

#include "win_text.h"

#include <commdlg.h>
#include <shellapi.h>

#include <fstream>

namespace {
enum Offset { kCopy, kSave, kPrint, kClear, kLog };

bool writeFile(const wchar_t* path, const std::string& text) {
    std::ofstream file(path, std::ios::out | std::ios::binary);
    file << text;
    file.close();
    return !file.fail();
}

void showError(HWND owner, const wchar_t* title, const wchar_t* message) {
    MessageBoxW(owner, message, title, MB_OK | MB_ICONERROR);
}
}

void SolutionView::create(Ui& ui, int firstId, const std::string& hint) {
    ui_ = &ui;
    firstId_ = firstId;
    hint_ = hint;
    heading_ = ui.label(L"Solution steps", Role::Heading, Surface::Card);
    copy_ = ui.button(firstId + kCopy, L"Copy", Surface::Card);
    save_ = ui.button(firstId + kSave, L"Save As", Surface::Card);
    print_ = ui.button(firstId + kPrint, L"Print", Surface::Card);
    clear_ = ui.button(firstId + kClear, L"Clear", Surface::Card);
    log_ = ui.log(firstId + kLog);
    setText(log_, hint_);
}

void SolutionView::collect(std::vector<HWND>& controls) const {
    controls.insert(controls.end(),
                    {heading_, copy_, save_, print_, clear_, log_});
}

void SolutionView::layout(const Box& box) {
    ui_->addCard(box);
    const int pad = Ui::kPadding;
    const int buttonHeight = 26;
    int right = box.x + box.width - pad;
    const auto placeButton = [&](HWND button, int width) {
        right -= width;
        ui_->place(button, right, box.y + 9, width, buttonHeight);
        right -= 6;
    };
    placeButton(clear_, 58);
    placeButton(print_, 58);
    placeButton(save_, 70);
    placeButton(copy_, 58);
    ui_->place(heading_, box.x + pad, box.y + 9, right - box.x - pad,
               buttonHeight);
    ui_->place(log_, box.x + pad, box.y + 43, box.width - 2 * pad,
               box.height - 43 - pad);
}

std::string SolutionView::text() const {
    return empty_ ? std::string() : getText(log_);
}

void SolutionView::append(const std::string& steps) {
    if (empty_) setText(log_, "");
    const int start = GetWindowTextLengthW(log_);
    SendMessageW(log_, EM_SETSEL, static_cast<WPARAM>(start), start);
    const std::wstring added = toWide((empty_ ? "" : "\r\n") + steps);
    SendMessageW(log_, EM_REPLACESEL, FALSE,
                 reinterpret_cast<LPARAM>(added.c_str()));

    // Show the new solution from its first line.
    const int skip = empty_ ? 0 : 2;
    const auto line = SendMessageW(log_, EM_LINEFROMCHAR,
                                   static_cast<WPARAM>(start + skip), 0);
    const auto top = SendMessageW(log_, EM_GETFIRSTVISIBLELINE, 0, 0);
    SendMessageW(log_, EM_LINESCROLL, 0, line - top);
    empty_ = false;
}

bool SolutionView::command(int id) {
    switch (id - firstId_) {
    case kCopy:
        if (empty_) {
            MessageBeep(MB_OK);
        } else if (!copyToClipboard(ui_->window(), text())) {
            showError(ui_->window(), L"Copy", L"Another program is using the clipboard. Try again.");
        }
        return true;
    case kSave: save(); return true;
    case kPrint: print(); return true;
    case kClear:
        empty_ = true;
        setText(log_, hint_);
        return true;
    default:
        return false;
    }
}

void SolutionView::save() {
    if (empty_) {
        showError(ui_->window(), L"Save As", L"There is no solution to save yet.");
        return;
    }
    wchar_t path[MAX_PATH] = L"solution.txt";
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = ui_->window();
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrFilter = L"Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
    dialog.lpstrDefExt = L"txt";
    dialog.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&dialog)) return;
    if (!writeFile(path, text())) {
        showError(ui_->window(), L"Save As", L"The file could not be written.");
    }
}

void SolutionView::print() {
    if (empty_) {
        showError(ui_->window(), L"Print", L"There is no solution to print yet.");
        return;
    }
    // The name must end in .txt: Windows picks the printing program by it.
    wchar_t folder[MAX_PATH + 1];
    if (!GetTempPathW(MAX_PATH + 1, folder)) return;
    const std::wstring path = std::wstring(folder) + L"DeltaWyeSolution.txt";
    const bool started =
        writeFile(path.c_str(), text()) &&
        reinterpret_cast<INT_PTR>(ShellExecuteW(ui_->window(), L"print",
                                                path.c_str(), nullptr, nullptr,
                                                SW_SHOWNORMAL)) > 32;
    if (!started) {
        showError(ui_->window(), L"Print",
                  L"Printing could not be started. Use Save As and print the file.");
    }
}
