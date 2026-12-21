#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif

#include "cli.h"
#include "electrical_types.h"

#include <windows.h>
#include <io.h>
#include <shellapi.h>

#include <cstdio>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {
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
}

int runCommandLine(int argc, char* argv[]) {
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
