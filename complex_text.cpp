#include "complex_text.h"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
const std::string kAngle = "∠";
const double kPi = std::acos(-1.0);

bool isDigit(char ch) { return ch >= '0' && ch <= '9'; }

void replaceAll(std::string& text, const std::string& from,
                const std::string& to) {
    for (std::size_t at = text.find(from); at != std::string::npos;
         at = text.find(from, at + to.size())) {
        text.replace(at, from.size(), to);
    }
}

bool takeSuffix(std::string& text, const std::string& suffix) {
    if (text.size() < suffix.size() ||
        text.compare(text.size() - suffix.size(), suffix.size(), suffix) != 0) {
        return false;
    }
    text.erase(text.size() - suffix.size());
    return true;
}

std::string normalize(const std::string& text) {
    std::string result;
    for (char ch : text) {
        if (!std::isspace(static_cast<unsigned char>(ch))) result += ch;
    }
    replaceAll(result, "\xC2\xA0", "");  // no-break space
    replaceAll(result, "−", "-");
    replaceAll(result, "·", "*");
    replaceAll(result, "\xC2\xB5", "u");  // micro sign
    replaceAll(result, "\xCE\xBC", "u");  // Greek mu
    replaceAll(result, "J", "j");
    return result;
}

double prefixScale(char prefix) {
    switch (prefix) {
    case 'G': return 1e9;
    case 'M': return 1e6;
    case 'k': return 1e3;
    case 'm': return 1e-3;
    case 'u': return 1e-6;
    case 'n': return 1e-9;
    case 'p': return 1e-12;
    default: return 0.0;
    }
}

// Reads an unsigned number at position, moving position past it.
bool scanNumber(const std::string& text, std::size_t& position, double& value) {
    std::size_t at = position;
    std::size_t digits = 0;
    while (at < text.size() && isDigit(text[at])) { ++at; ++digits; }
    if (at < text.size() && text[at] == '.') {
        ++at;
        while (at < text.size() && isDigit(text[at])) { ++at; ++digits; }
    }
    if (digits == 0) return false;

    if (at < text.size() && (text[at] == 'e' || text[at] == 'E')) {
        std::size_t exponent = at + 1;
        if (exponent < text.size() &&
            (text[exponent] == '+' || text[exponent] == '-')) {
            ++exponent;
        }
        if (exponent < text.size() && isDigit(text[exponent])) {
            while (exponent < text.size() && isDigit(text[exponent])) ++exponent;
            at = exponent;
        }
    }
    value = std::strtod(text.substr(position, at - position).c_str(), nullptr);

    if (at < text.size() && prefixScale(text[at]) != 0.0) {
        value *= prefixScale(text[at]);
        ++at;
    }
    position = at;
    return std::isfinite(value);
}

bool parseSigned(const std::string& text, double& value) {
    std::size_t at = 0;
    double sign = 1.0;
    if (!text.empty() && (text[0] == '+' || text[0] == '-')) {
        if (text[0] == '-') sign = -1.0;
        at = 1;
    }
    if (!scanNumber(text, at, value) || at != text.size()) return false;
    value *= sign;
    return true;
}

bool parseAngle(std::string text, AngleUnit unit, double& radians) {
    if (takeSuffix(text, "°") || takeSuffix(text, "deg")) {
        unit = AngleUnit::Degrees;
    } else if (takeSuffix(text, "rad")) {
        unit = AngleUnit::Radians;
    }
    if (!parseSigned(text, radians)) return false;
    if (unit == AngleUnit::Degrees) radians *= kPi / 180.0;
    return true;
}

bool finishPolar(const std::string& magnitudeText, const std::string& angle,
                 AngleUnit unit, ParsedComplex& result, std::string& error) {
    double magnitude = 0.0;
    double radians = 0.0;
    if (!parseSigned(magnitudeText, magnitude)) {
        error = "The magnitude must be a number, as in 5∠30";
        return false;
    }
    if (magnitude < 0.0) {
        error = "The magnitude cannot be negative";
        return false;
    }
    if (!parseAngle(angle, unit, radians)) {
        error = "The angle must be a number, as in 5∠30";
        return false;
    }
    result.value = snapToZero({magnitude * std::cos(radians),
                               magnitude * std::sin(radians)}, magnitude);
    result.polar = true;
    return true;
}

bool parseExponential(const std::string& text, std::size_t marker,
                      AngleUnit unit, ParsedComplex& result,
                      std::string& error) {
    std::string magnitude = text.substr(0, marker);
    takeSuffix(magnitude, "*");
    if (magnitude.empty()) magnitude = "1";

    std::string exponent = text.substr(marker + 2);
    if (exponent.size() >= 2 && exponent.front() == '(' &&
        exponent.back() == ')') {
        exponent = exponent.substr(1, exponent.size() - 2);
    }
    const std::size_t j = exponent.find('j');
    if (j == std::string::npos) {
        error = "The exponent needs j, as in 5e^(j30)";
        return false;
    }
    exponent.erase(j, 1);
    return finishPolar(magnitude, exponent, unit, result, error);
}

bool parseRectangularTerms(const std::string& text, ParsedComplex& result,
                           std::string& error) {
    double real = 0.0;
    double imaginary = 0.0;
    bool haveReal = false;
    bool haveImaginary = false;
    std::size_t at = 0;
    while (at < text.size()) {
        double sign = 1.0;
        if (text[at] == '+' || text[at] == '-') {
            if (text[at] == '-') sign = -1.0;
            ++at;
        } else if (at != 0) {
            error = "Not recognized. Try 3+4j or 5∠30";
            return false;
        }
        bool hasJ = at < text.size() && text[at] == 'j';
        if (hasJ) ++at;
        double number = 1.0;
        const bool hasNumber = scanNumber(text, at, number);
        if (!hasJ && hasNumber && at < text.size() && text[at] == 'j') {
            hasJ = true;
            ++at;
        }
        if (!hasJ && !hasNumber) {
            error = at >= text.size() ? "The value is incomplete"
                                      : "Not recognized. Try 3+4j or 5∠30";
            return false;
        }
        bool& seen = hasJ ? haveImaginary : haveReal;
        if (seen) {
            error = hasJ ? "There are two imaginary parts"
                         : "There are two real parts. Mark one with j";
            return false;
        }
        seen = true;
        (hasJ ? imaginary : real) = sign * number;
    }
    result.value = Rectangular(real, imaginary);
    result.polar = false;
    return true;
}

std::string printNumber(double value, int digits) {
    char buffer[40];
    std::snprintf(buffer, sizeof(buffer), "%.*g", digits,
                  value == 0.0 ? 0.0 : value);  // no negative zero
    return buffer;
}

// Rounding noise can leave a half turn just past -180°; show it as 180°.
std::string printDegrees(double radians, int digits) {
    const std::string text = printNumber(radians * 180.0 / kPi, digits);
    return text == "-180" ? "180" : text;
}

// The power of ten, a multiple of three, that leaves 1 to 999 in front.
int engineeringExponent(double value) {
    if (value == 0.0 || !std::isfinite(value)) return 0;
    // Round first, so that 999999.99 becomes 1×10⁶ and not 1000×10³.
    const double shown = std::strtod(printNumber(std::abs(value), 6).c_str(),
                                     nullptr);
    return static_cast<int>(std::floor(std::log10(shown) / 3.0 + 1e-12)) * 3;
}

std::string superscript(int value) {
    static const char* const digits[] = {"⁰", "¹", "²", "³", "⁴",
                                         "⁵", "⁶", "⁷", "⁸", "⁹"};
    std::string result;
    for (char ch : std::to_string(value)) {
        result += ch == '-' ? "⁻" : digits[ch - '0'];
    }
    return result;
}

// What follows a number scaled by 10^exponent: " kΩ", "×10³", " Ω" or nothing.
std::string scaleSuffix(int exponent, const std::string& unit) {
    static const char* const prefixes[] = {"p", "n", "\xC2\xB5", "m",
                                           "", "k", "M", "G"};
    // A prefix on a squared unit would be squared too, so those use powers.
    const bool squared = unit.find("²") != std::string::npos;
    if (!unit.empty() && !squared && exponent >= -12 && exponent <= 9) {
        return " " + std::string(prefixes[exponent / 3 + 4]) + unit;
    }
    std::string result;
    if (exponent != 0) result = "×10" + superscript(exponent);
    if (!unit.empty()) result += " " + unit;
    return result;
}

int exponentFor(double value, const NumberFormat& format) {
    return format.notation == Notation::Engineering ? engineeringExponent(value)
                                                    : 0;
}
}

Rectangular snapToZero(const Rectangular& value, double scale) {
    const double limit = std::abs(scale) * 1e-14;
    return {std::abs(value.real()) <= limit ? 0.0 : value.real(),
            std::abs(value.imag()) <= limit ? 0.0 : value.imag()};
}

bool parseComplex(const std::string& input, AngleUnit unit,
                  ParsedComplex& result, std::string& error) {
    const std::string text = normalize(input);
    if (text.empty()) {
        error = "Enter a value";
        return false;
    }
    if (text.find_first_of("iI") != std::string::npos) {
        error = "Use j for the imaginary unit, not i";
        return false;
    }

    bool parsed = false;
    std::size_t marker = text.find(kAngle);
    std::size_t markerSize = kAngle.size();
    if (marker == std::string::npos) {
        marker = text.find_first_of("<@");
        markerSize = 1;
    }
    const std::size_t exponential = text.find("e^");
    if (marker != std::string::npos) {
        parsed = finishPolar(text.substr(0, marker),
                             text.substr(marker + markerSize), unit, result,
                             error);
    } else if (exponential != std::string::npos) {
        parsed = parseExponential(text, exponential, unit, result, error);
    } else {
        parsed = parseRectangularTerms(text, result, error);
    }
    if (parsed && !std::isfinite(std::abs(result.value))) {
        error = "The value is too large";
        return false;
    }
    return parsed;
}

std::string changeAngleUnit(const std::string& text, AngleUnit from,
                            AngleUnit to) {
    ParsedComplex before;
    ParsedComplex after;
    std::string error;
    if (from == to || !parseComplex(text, from, before, error)) return text;
    if (parseComplex(text, to, after, error) && after.value == before.value) {
        return text;
    }
    return polarEntry(before.value, to);
}

bool parseReal(const std::string& text, double& value) {
    return parseSigned(normalize(text), value);
}

std::string numberText(double value, const NumberFormat& format,
                       const std::string& unit) {
    const int exponent = exponentFor(value, format);
    return printNumber(value / std::pow(10.0, exponent), 6) +
           scaleSuffix(exponent, unit);
}

std::string angleText(double radians, const NumberFormat& format) {
    if (format.angle == AngleUnit::Radians) {
        return printNumber(radians, 6) + " rad";
    }
    return printDegrees(radians, 6) + "°";
}

std::string rectText(const Rectangular& input, const NumberFormat& format,
                     const std::string& unit) {
    const Rectangular value = snapToZero(input, std::abs(input));
    const int exponent = exponentFor(
        std::fmax(std::abs(value.real()), std::abs(value.imag())), format);
    const double scale = std::pow(10.0, exponent);
    const std::string body = printNumber(value.real() / scale, 6) +
                             (value.imag() < 0.0 ? " - " : " + ") +
                             printNumber(std::abs(value.imag()) / scale, 6) + "j";
    const std::string suffix = scaleSuffix(exponent, unit);
    return suffix.empty() ? body : "(" + body + ")" + suffix;
}

std::string polarText(const Rectangular& input, const NumberFormat& format,
                      const std::string& unit) {
    const Rectangular value = snapToZero(input, std::abs(input));
    return numberText(std::abs(value), format, unit) + " ∠ " +
           angleText(std::arg(value), format);
}

std::string exponentialText(const Rectangular& input,
                            const NumberFormat& format) {
    const Rectangular value = snapToZero(input, std::abs(input));
    const double radians = std::arg(value);
    return numberText(std::abs(value), format) + "·e^(" +
           (radians < 0.0 ? "-j" : "j") + angleText(std::abs(radians), format) +
           ")";
}

std::string realEntry(double value) { return printNumber(value, 12); }

std::string angleEntry(double radians, AngleUnit unit) {
    return unit == AngleUnit::Degrees ? printDegrees(radians, 12)
                                      : realEntry(radians);
}

std::string rectEntry(const Rectangular& value) {
    return realEntry(value.real()) + (value.imag() < 0.0 ? "-" : "+") +
           realEntry(std::abs(value.imag())) + "j";
}

std::string polarEntry(const Rectangular& value, AngleUnit unit) {
    return realEntry(std::abs(value)) + kAngle +
           angleEntry(std::arg(value), unit);
}
