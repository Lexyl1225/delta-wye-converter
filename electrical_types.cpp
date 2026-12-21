#include "electrical_types.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <regex>
#include <sstream>

namespace {
double rounded(double value, int places = 12) {
    const double scale = std::pow(10.0, places);
    return std::round(value * scale) / scale;
}

std::string trim(const std::string& text) {
    const std::string whitespace = " \t\r\n";
    const std::size_t first = text.find_first_not_of(whitespace);
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last = text.find_last_not_of(whitespace);
    return text.substr(first, last - first + 1);
}

std::string removeSpaces(const std::string& text) {
    std::string result = text;
    result.erase(std::remove_if(result.begin(), result.end(),
                                [](unsigned char ch) {
                                    return std::isspace(ch) != 0;
                                }),
                 result.end());
    return result;
}

std::string formatNumber(double value) {
    value = rounded(value, 12);
    if (std::abs(value) < 1e-12) {
        value = 0.0;
    }
    std::ostringstream stream;
    stream << std::setprecision(12) << std::defaultfloat << value;
    return stream.str();
}
}

bool parseRectangular(const std::string& text, Rectangular& value) {
    std::string normalized = removeSpaces(text);
    std::transform(normalized.begin(), normalized.end(), normalized.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });

    normalized = removeSpaces(normalized);
    if (normalized.empty()) {
        return false;
    }

    try {
        std::regex pattern(
            R"(^([+-]?(?:\d+(?:\.\d*)?|\.\d+))([+-]j(?:\d+(?:\.\d*)?|\.\d+))?$)",
            std::regex::icase);
        std::smatch match;
        if (!std::regex_match(normalized, match, pattern)) {
            return false;
        }

        const double real = std::stod(match[1].str());
        double imaginary = 0.0;
        if (match[2].matched) {
            std::string imagText = match[2].str();
            if (imagText.find('j') == std::string::npos) {
                return false;
            }
            imagText.erase(imagText.find('j'), 1);
            imaginary = std::stod(imagText);
        }
        value = Rectangular(real, imaginary);
        return std::isfinite(real) && std::isfinite(imaginary);
    } catch (...) {
        return false;
    }
}

Rectangular add(const Rectangular& left, const Rectangular& right) {
    return left + right;
}

Rectangular subtract(const Rectangular& left, const Rectangular& right) {
    return left - right;
}

Rectangular multiply(const Rectangular& left, const Rectangular& right) {
    return left * right;
}

bool divide(const Rectangular& numerator, const Rectangular& denominator,
            Rectangular& result) {
    if (std::abs(denominator.real()) < 1e-15 &&
        std::abs(denominator.imag()) < 1e-15) {
        return false;
    }
    result = numerator / denominator;
    return true;
}

bool parsePolar(const std::string& text, Polar& value) {
    std::string normalized = trim(text);
    normalized = removeSpaces(normalized);

    std::size_t anglePosition = normalized.find("\xE2\x88\xA0");
    if (anglePosition == std::string::npos) {
        anglePosition = normalized.find('<');
    }
    if (anglePosition == std::string::npos) {
        anglePosition = normalized.find('@');
    }
    if (anglePosition == std::string::npos ||
        anglePosition == 0 ||
        anglePosition + 1 >= normalized.size()) {
        return false;
    }

    try {
        const std::string magnitudeText = normalized.substr(0, anglePosition);
        std::size_t angleStart = anglePosition + 1;
        if (normalized.compare(anglePosition, 3, "\xE2\x88\xA0") == 0) {
            angleStart = anglePosition + 3;
        }
        const std::string angleText = normalized.substr(angleStart);
        std::size_t magnitudeEnd = 0;
        std::size_t angleEnd = 0;
        value.magnitude = std::stod(magnitudeText, &magnitudeEnd);
        value.angle_degrees = std::stod(angleText, &angleEnd);
        return magnitudeEnd == magnitudeText.size() &&
               angleEnd == angleText.size() &&
               std::isfinite(value.magnitude) &&
               std::isfinite(value.angle_degrees) &&
               value.magnitude >= 0.0;
    } catch (...) {
        return false;
    }
}

Polar toPolar(const Rectangular& value) {
    Polar result;
    result.magnitude = std::hypot(value.real(), value.imag());
    result.angle_degrees = result.magnitude == 0.0
                               ? 0.0
                               : std::atan2(value.imag(), value.real()) *
                                     180.0 / std::acos(-1.0);
    result.magnitude = rounded(result.magnitude);
    result.angle_degrees = rounded(result.angle_degrees);
    return result;
}

Rectangular toRectangular(const Polar& value) {
    const double radians = value.angle_degrees * std::acos(-1.0) / 180.0;
    const double real = rounded(value.magnitude * std::cos(radians));
    const double imaginary = rounded(value.magnitude * std::sin(radians));
    return Rectangular(real, imaginary);
}

std::string formatRectangular(const Rectangular& value) {
    const double real = rounded(value.real());
    const double imaginary = rounded(value.imag());
    const char sign = imaginary >= 0.0 ? '+' : '-';
    return formatNumber(real) + sign + "j" +
           formatNumber(std::abs(imaginary));
}

std::string formatPolar(const Rectangular& value) {
    const Polar polar = toPolar(value);
    return formatNumber(polar.magnitude) + "\xE2\x88\xA0" +
           formatNumber(polar.angle_degrees);
}

bool deltaToWye(const Rectangular& zab, const Rectangular& zbc,
                const Rectangular& zca, Rectangular& za,
                Rectangular& zb, Rectangular& zc) {
    const Rectangular sum = add(add(zab, zbc), zca);
    if (std::abs(sum.real()) < 1e-15 && std::abs(sum.imag()) < 1e-15) {
        return false;
    }
    Rectangular result;
    if (!divide(multiply(zab, zca), sum, result)) return false;
    za = result;
    if (!divide(multiply(zab, zbc), sum, result)) return false;
    zb = result;
    if (!divide(multiply(zbc, zca), sum, result)) return false;
    zc = result;
    return true;
}

bool wyeToDelta(const Rectangular& za, const Rectangular& zb,
                const Rectangular& zc, Rectangular& zab,
                Rectangular& zbc, Rectangular& zca) {
    const Rectangular numerator =
        add(add(multiply(za, zb), multiply(za, zc)), multiply(zb, zc));

    if (!divide(numerator, zc, zab) ||
        !divide(numerator, za, zbc) ||
        !divide(numerator, zb, zca)) {
        return false;
    }
    return true;
}
