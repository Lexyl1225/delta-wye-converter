#include "electrical_types.h"

#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    Rectangular input;
    assert(parseRectangular(" 3 + j4 ", input));
    assert(std::abs(input.real() - 3.0) < 1e-12);
    assert(std::abs(input.imag() - 4.0) < 1e-12);

    Rectangular upper;
    assert(parseRectangular("3+J4", upper));
    assert(upper == input);
    assert(!parseRectangular("3J+4", upper));

    const Polar polar = toPolar(input);
    assert(std::abs(polar.magnitude - 5.0) < 1e-12);
    assert(std::abs(polar.angle_degrees - 53.130102354156) < 1e-9);
    assert(formatPolar(input).find("\xE2\x88\xA0") != std::string::npos);

    Polar parsed;
    assert(parsePolar("5.8\xE2\x88\xA0-70", parsed));
    assert(parsed.magnitude == 5.8 && parsed.angle_degrees == -70.0);
    assert(parsePolar(" 3 < 60 ", parsed));
    assert(std::abs(toRectangular(parsed).real() - 1.5) < 1e-9);
    assert(!parsePolar("3", parsed));
    assert(!parsePolar("-3<60", parsed));
    assert(!parsePolar("3<60abc", parsed));
    assert(!parsePolar("3+j4<60", parsed));

    Rectangular zab, zbc, zca, za, zb, zc;
    assert(parseRectangular("3+j4", zab));
    assert(parseRectangular("5-j2", zbc));
    assert(parseRectangular("6+j1", zca));
    assert(deltaToWye(zab, zbc, zca, za, zb, zc));

    Rectangular outZab, outZbc, outZca;
    assert(wyeToDelta(za, zb, zc, outZab, outZbc, outZca));
    assert(std::abs(outZab.real() - zab.real()) < 1e-9);
    assert(std::abs(outZab.imag() - zab.imag()) < 1e-9);

    assert(!parseRectangular("abc", input));
    assert(!divide(Rectangular(1.0, 0.0), Rectangular(0.0, 0.0), input));

    std::cout << "All electrical type tests passed.\n";
    return 0;
}
