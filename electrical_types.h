#pragma once

#include <complex>
#include <string>

struct Polar {
    double magnitude;
    double angle_degrees;
};

using Rectangular = std::complex<double>;

bool parseRectangular(const std::string& text, Rectangular& value);
Rectangular add(const Rectangular& left, const Rectangular& right);
Rectangular subtract(const Rectangular& left, const Rectangular& right);
Rectangular multiply(const Rectangular& left, const Rectangular& right);
bool divide(const Rectangular& numerator, const Rectangular& denominator,
            Rectangular& result);

bool parsePolar(const std::string& text, Polar& value);
Polar toPolar(const Rectangular& value);
Rectangular toRectangular(const Polar& value);

std::string formatRectangular(const Rectangular& value);
std::string formatPolar(const Rectangular& value);

bool deltaToWye(const Rectangular& zab, const Rectangular& zbc,
                const Rectangular& zca, Rectangular& za,
                Rectangular& zb, Rectangular& zc);
bool wyeToDelta(const Rectangular& za, const Rectangular& zb,
                const Rectangular& zc, Rectangular& zab,
                Rectangular& zbc, Rectangular& zca);
