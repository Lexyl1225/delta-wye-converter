# DELTA ↔ WYE Converter (Rectangular ↔ Polar)

A native Windows application, written in C++17 with the Win32 API, that converts
three-phase impedances between Delta (Δ) and Wye (Y) configurations. Impedances
are entered in rectangular form (a±jb), or also in polar form on the command
line and in the single-value converter, and results are shown in both
rectangular (a±jb) and polar (a∠θ, in degrees) form.

## Features

- Convert Δ → Y and Y → Δ using the standard network formulas
- Convert single values between rectangular and polar form
- Circuit diagram showing how the Delta and Wye impedances relate to buses A, B and C
- Input validation for rectangular form
- Scrollable solution log with Copy, Save As (.txt) and Print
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
- `test_electrical_types.exe` – the calculation tests

Run the tests with:

```bat
.\test_electrical_types.exe
```

## Installer

Run `build.bat` first, then compile `DeltaWyeConverter_Installer.iss` with
[Inno Setup 6.3 or later](https://jrsoftware.org/isinfo.php): open it in the IDE and
press F9. The setup program is written to the `installer` folder.

## Usage

### GUI

Run `DeltaWyeConverter.exe` without arguments.

1. For Δ → Y, enter `Zab`, `Zbc` and `Zca` in the left panel and click `COMPUTE`.
2. For Y → Δ, enter `Za`, `Zb` and `Zc` in the right panel and click `COMPUTE`.
3. Click `Convert to Polar` to show that panel's results in polar form.
4. To convert a single value, use the `RECTANGULAR <-> POLAR` panel at the bottom
   right. Enter `Rect` and click `To Polar`, or enter `Polar` (for example
   `5<53.13`) and click `To Rect`.
5. Each result is added to the solution log at the bottom. Use `Copy`, `Save As`,
   `Print` or `Clear Solution` as needed.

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

- Use `a+jb` or `a-jb`, with the `j` before the imaginary value. Spaces are ignored, and `J` also works.
- Valid: `3+j4`, `5-j2`, `-2+j1.5`, `0+j8`, `7`
- Not valid: `3+4j`, `j8` (write `0+j8`)

Polar values (`--polar-input`, `--polar-to-rect` and the GUI's `Polar` box):

- Use `r∠θ`, with θ in degrees and r not negative. If `∠` is hard to type, use `<` instead: `"3<60"`.
- On the command line, keep the quotes; the shell treats an unquoted `<` as a redirection.
- Valid: `3∠60`, `5.8∠-70`, `21<88`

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

- `main.cpp` – Win32 GUI, circuit diagram and command-line interface
- `electrical_types.h` / `electrical_types.cpp` – parsing, complex arithmetic and conversion formulas
- `test_electrical_types.cpp` – calculation tests
- `build.bat` – build script
- `DeltaWyeConverter_Installer.iss` – Inno Setup installer script
- `IIEE2.ico` / `app.rc` – application icon and the resource script that embeds it

## License

MIT License. See [LICENSE](LICENSE).
