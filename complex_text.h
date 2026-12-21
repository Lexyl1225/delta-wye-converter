#pragma once

// Reading and writing complex numbers the way engineers type them. The
// imaginary unit is always j.

#include "electrical_types.h"

#include <string>

enum class AngleUnit { Degrees, Radians };
enum class Notation { Decimal, Engineering };

struct NumberFormat {
    AngleUnit angle = AngleUnit::Degrees;
    Notation notation = Notation::Decimal;
};

struct ParsedComplex {
    Rectangular value;
    bool polar = false;  // entered in polar or exponential form
};

// Accepts rectangular (3+4j, 3+j4, -2j, 7), polar (5∠30, 5<30°, 5∠0.5rad) and
// exponential (5e^(j30)) forms. Numbers may use exponents (1.5e3) or SI
// prefixes (4.7k). Angles without a unit are in defaultUnit. On failure, error
// says what is wrong in terms a user can act on.
bool parseComplex(const std::string& text, AngleUnit defaultUnit,
                  ParsedComplex& result, std::string& error);
bool parseReal(const std::string& text, double& value);

// Text for display, to six significant digits. A unit such as "Ω" is optional.
std::string numberText(double value, const NumberFormat& format,
                       const std::string& unit = "");
std::string angleText(double radians, const NumberFormat& format);
std::string rectText(const Rectangular& value, const NumberFormat& format,
                     const std::string& unit = "");
std::string polarText(const Rectangular& value, const NumberFormat& format,
                      const std::string& unit = "");
std::string exponentialText(const Rectangular& value,
                            const NumberFormat& format);

// Text for input fields: more digits, and always readable by parseComplex.
std::string realEntry(double value);
std::string angleEntry(double radians, AngleUnit unit);
std::string rectEntry(const Rectangular& value);
std::string polarEntry(const Rectangular& value, AngleUnit unit);

// Rewrites an angle typed without a unit so that the value stays the same when
// the default unit changes. Other text is returned as it is.
std::string changeAngleUnit(const std::string& text, AngleUnit from,
                            AngleUnit to);

// Replaces components that are only rounding noise next to scale with zero.
Rectangular snapToZero(const Rectangular& value, double scale);
