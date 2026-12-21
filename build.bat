@echo off
setlocal

where g++ >nul 2>nul
if errorlevel 1 (
    echo Error: g++ was not found in PATH.
    echo Install MSYS2 UCRT64 and add C:\msys64\ucrt64\bin to PATH.
    exit /b 1
)

windres app.rc -o app_icon.o
if errorlevel 1 exit /b 1

rem -mwindows stops a console window from opening with the GUI.
rem -static builds the g++ runtime into the .exe so it runs without MSYS2.
g++ -std=c++17 -O2 -Wall -Wextra -pedantic -static -mwindows ^
    main.cpp cli.cpp gui.cpp ui.cpp win_text.cpp solution_view.cpp ^
    converter_panel.cpp calculator_panel.cpp ^
    electrical_types.cpp complex_text.cpp solver.cpp app_icon.o ^
    -lcomctl32 -lcomdlg32 -ldwmapi -lgdiplus -lole32 -lgdi32 -luser32 ^
    -lshell32 -luxtheme -ladvapi32 -o DeltaWyeConverter.exe
set BUILD_RESULT=%errorlevel%
del app_icon.o
if not %BUILD_RESULT%==0 exit /b 1

g++ -std=c++17 -O2 -Wall -Wextra -pedantic -static ^
    electrical_types.cpp test_electrical_types.cpp ^
    -o test_electrical_types.exe
if errorlevel 1 exit /b 1

g++ -std=c++17 -O2 -Wall -Wextra -pedantic -static ^
    electrical_types.cpp complex_text.cpp solver.cpp test_solver.cpp ^
    -o test_solver.exe
if errorlevel 1 exit /b 1

echo Built DeltaWyeConverter.exe, test_electrical_types.exe and test_solver.exe
