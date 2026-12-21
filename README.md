# DELTA ↔ WYE Converter and Complex Calculator

A native Windows application, written in C++17 with the Win32 API, for
three-phase and AC circuit work. It converts impedances between Delta (Δ) and
Wye (Y) configurations, and has a complex number calculator beside the
converter. Both show their working step by step.

## Features

- Convert Δ → Y and Y → Δ, with a circuit diagram
- Complex calculator: add, subtract, multiply, divide, series and parallel
  impedance, rectangular ↔ polar, magnitude and angle, conjugate, reciprocal,
  powers and roots
- Rectangular, polar and exponential input, checked as you type
- Degrees or radians, decimal or engineering notation, light or dark theme
- Step-by-step solutions with Copy, Save As (.txt) and Print
- Full keyboard use and sharp text on high-DPI screens
- Command-line mode for conversions without the GUI

## Requirements

- 64-bit Windows 10 or later
- To build: `g++` with C++17 support. [MSYS2](https://www.msys2.org/) UCRT64 is
  recommended, with `C:\msys64\ucrt64\bin` on your `PATH`.

The g++ runtime is built into the executable, so running it needs nothing beyond
Windows itself.

## Build

From PowerShell or Command Prompt, in the project folder:

```bat
.\build.bat
```

This creates:

- `DeltaWyeConverter.exe` – the application
- `test_electrical_types.exe` and `test_solver.exe` – the calculation tests

Run the tests with:

```bat
.\test_electrical_types.exe
.\test_solver.exe
```

## Installer

Run `build.bat` first, then compile `DeltaWyeConverter_Installer.iss` with
[Inno Setup 6.3 or later](https://jrsoftware.org/isinfo.php): open it in the IDE and
press F9. The setup program is written to the `installer` folder.

## Usage

### GUI

Run `DeltaWyeConverter.exe` without arguments.

The converter is on the left and the calculator on the right. In a narrow window
they become two tabs. The buttons at the top right set the angle unit, the number
notation and the theme for both.

**Converter**

1. Choose `Delta → Wye` or `Wye → Delta`.
2. Enter the three impedances and press Enter or click `Compute`.

**Calculator**

1. Enter `A` and `B` as text, or as two parts (`Real / Imag` or `Mag / Angle`).
   The line below each value shows how it was read.
2. For three or more values, list the rest in `More`, separated by semicolons.
   They are used by the operations on `A` and `B`, including series and parallel.
3. Click an operation. Powers and roots use `n`. Enter repeats the last operation.
4. `Use as A` puts the result in `A` for the next calculation.

Results show six significant digits. `Use as A` and the command line keep twelve.

### Command line

```bat
.\DeltaWyeConverter.exe --delta "3+j4" "5-j2" "6+j1"
.\DeltaWyeConverter.exe --delta --polar-input "3∠60" "5.8∠70" "21∠88"
.\DeltaWyeConverter.exe --wye "1+j1" "2+j0" "3+j2"
.\DeltaWyeConverter.exe --wye --polar-input "3∠60" "5.8∠70" "21∠88"
.\DeltaWyeConverter.exe --rect-to-polar "3+j4"
.\DeltaWyeConverter.exe --polar-to-rect "5∠53.130102354156"
```

`--delta` takes Zab, Zbc, Zca. `--wye` takes Za, Zb, Zc. Add
`--polar-input` right after either one to enter the impedances in polar form.
`--polar-to-rect` takes one polar value.

Because this is a GUI application, the shell does not wait for it, so the prompt
may appear before the result. To wait for it in PowerShell:

```powershell
Start-Process .\DeltaWyeConverter.exe -ArgumentList '--rect-to-polar','3+j4' -NoNewWindow -Wait
```

In Command Prompt, use `start /wait "" DeltaWyeConverter.exe --rect-to-polar "3+j4"`.

If the console font has no `∠` symbol (Consolas, for example), angles are printed
as `5<53.13` instead of `5∠53.13`. Output redirected to a file is UTF-8 and always
uses `∠`.

## Input Format

In the GUI, with `j` as the imaginary unit (`i` is not accepted):

| Form | Examples |
| --- | --- |
| Rectangular | `3+4j`, `3+j4`, `-2j`, `7` |
| Polar | `5∠30`, `5<30`, `5∠0.52rad`, `5∠30°` |
| Exponential | `5e^(j30)` |

- Typing `<` enters `∠`.
- Angles use the selected unit unless you add `°`, `deg` or `rad`. This also
  applies to the exponential form.
- Numbers can use exponents (`1.5e3`) or the prefixes `p n u m k M G` (`4.7k`).

On the command line:

- Rectangular values are `a+jb` or `a-jb`, with the `j` before the imaginary
  value: `3+j4`, `5-j2`, `7`. Write `0+j8`, not `j8`.
- Polar values are `r∠θ` or `r<θ`, with θ in degrees and r not negative:
  `3∠60`, `5.8<-70`. Keep the quotes; the shell treats an unquoted `<` as a
  redirection.

## Formulas

Delta → Wye:

```text
Za = (Zab × Zca) / (Zab + Zbc + Zca)
Zb = (Zab × Zbc) / (Zab + Zbc + Zca)
Zc = (Zbc × Zca) / (Zab + Zbc + Zca)
```

Wye → Delta:

```text
Zab = (Za×Zb + Za×Zc + Zb×Zc) / Zc
Zbc = (Za×Zb + Za×Zc + Zb×Zc) / Za
Zca = (Za×Zb + Za×Zc + Zb×Zc) / Zb
```

## Project Files

- `main.cpp` – starts the GUI or the command line
- `gui` – main window, layout and settings
- `converter_panel`, `calculator_panel`, `solution_view` – the parts of the window
- `ui` – theme, fonts and themed controls
- `cli` – command-line interface
- `solver` – calculations with their worked steps
- `complex_text` – reading and formatting complex numbers
- `win_text` – text conversion and clipboard
- `electrical_types` – conversion formulas and command-line parsing
- `test_electrical_types.cpp`, `test_solver.cpp` – calculation tests
- `build.bat` – build script
- `DeltaWyeConverter_Installer.iss` – Inno Setup installer script
- `IIEE2.ico`, `app.manifest`, `app.rc` – icon, Windows settings and the script that embeds them

## License

MIT License. See [LICENSE](LICENSE).
