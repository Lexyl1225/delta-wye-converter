#include "solver.h"

#include <cassert>
#include <cmath>
#include <iostream>

namespace {
const NumberFormat kDegrees{AngleUnit::Degrees, Notation::Decimal};

Rectangular value(const std::string& text, AngleUnit unit = AngleUnit::Degrees) {
    ParsedComplex parsed;
    std::string error;
    const bool ok = parseComplex(text, unit, parsed, error);
    if (!ok) std::cerr << text << ": " << error << '\n';
    assert(ok);
    return parsed.value;
}

bool rejects(const std::string& text) {
    ParsedComplex parsed;
    std::string error;
    return !parseComplex(text, AngleUnit::Degrees, parsed, error) &&
           !error.empty();
}

bool near(const Rectangular& left, const Rectangular& right) {
    return std::abs(left - right) < 1e-9;
}

Solution run(Operation operation, const std::vector<std::string>& texts,
             double n = 2.0) {
    std::vector<Operand> operands;
    for (const std::string& text : texts) {
        Operand operand;
        operand.name = std::string(1, static_cast<char>('A' + operands.size()));
        std::string error;
        assert(parseComplex(text, AngleUnit::Degrees, operand.input, error));
        operands.push_back(operand);
    }
    return solve(operation, operands, n, kDegrees);
}

void testParsing() {
    assert(near(value("3+4j"), {3, 4}));
    assert(near(value(" 3 + j4 "), {3, 4}));
    assert(near(value("-2.5 − 7.1J"), {-2.5, -7.1}));
    assert(near(value("j"), {0, 1}));
    assert(near(value("-j2"), {0, -2}));
    assert(near(value("4j+3"), {3, 4}));
    assert(near(value("7"), {7, 0}));
    assert(near(value("1.5e3-2e-1j"), {1500, -0.2}));
    assert(near(value("4.7k+2.2kj"), {4700, 2200}));
    assert(near(value("5∠90"), {0, 5}));
    assert(near(value("5<-90°"), {0, -5}));
    assert(near(value("2∠1.5707963267948966rad"), {0, 2}));
    assert(near(value("2∠180deg", AngleUnit::Radians), {-2, 0}));
    assert(near(value("5e^(j90)"), {0, 5}));
    assert(near(value("5·e^(-j90°)"), {0, -5}));
    assert(near(value("e^j180"), {-1, 0}));
    for (const char* text : {"", "3+4i", "3+", "3+4", "3j+4j", "abc", "-5∠30",
                             "5∠", "∠30", "3++4j", "5e^30", "3 4j5", "1e999",
                             "3+4jj"}) {
        if (!rejects(text)) std::cerr << "Accepted: " << text << '\n';
        assert(rejects(text));
    }
    // Entry text reads back as the same value.
    const Rectangular original(-1.25, -7.5);
    assert(near(value(rectEntry(original)), original));
    assert(near(value(polarEntry(original, AngleUnit::Degrees)), original));
    assert(near(value(polarEntry(original, AngleUnit::Radians),
                      AngleUnit::Radians), original));

    const AngleUnit degrees = AngleUnit::Degrees;
    const AngleUnit radians = AngleUnit::Radians;
    assert(near(value(changeAngleUnit("5∠30", degrees, radians), radians),
                value("5∠30")));
    assert(changeAngleUnit("3+4j", degrees, radians) == "3+4j");
    assert(changeAngleUnit("5∠30°", degrees, radians) == "5∠30°");
    assert(changeAngleUnit("5∠3.14159265359", radians, degrees) == "5∠180");
    assert(changeAngleUnit("oops", degrees, radians) == "oops");
}

void testFormatting() {
    const NumberFormat radians{AngleUnit::Radians, Notation::Decimal};
    const NumberFormat engineering{AngleUnit::Degrees, Notation::Engineering};
    assert(rectText({3, -4}, kDegrees) == "3 - 4j");
    assert(polarText({3, 4}, kDegrees) == "5 ∠ 53.1301°");
    assert(polarText({3, 4}, radians) == "5 ∠ 0.927295 rad");
    assert(exponentialText({3, -4}, kDegrees) == "5·e^(-j53.1301°)");
    assert(near(value(exponentialText({0, -4}, kDegrees)), {0, -4}));
    assert(numberText(12500, engineering) == "12.5×10³");
    assert(numberText(1000, engineering) == "1×10³");
    assert(numberText(999999.99, engineering) == "1×10⁶");
    assert(numberText(0.0047, engineering, "Ω") == "4.7 mΩ");
    assert(numberText(4700, engineering, "Ω²") == "4.7×10³ Ω²");
    assert(rectText({1500, 2200}, engineering, "Ω") == "(1.5 + 2.2j) kΩ");
    assert(rectText({3, 4}, engineering) == "3 + 4j");
}

void testOperations() {
    assert(near(run(Operation::Add, {"3+4j", "5∠90", "1-1j"}).result, {4, 8}));
    assert(near(run(Operation::Subtract, {"3+4j", "1+1j"}).result, {2, 3}));
    assert(run(Operation::Subtract, {"0.3", "0.1", "0.2"}).result ==
           Rectangular());
    assert(near(run(Operation::Multiply, {"3+4j", "1+2j"}).result, {-5, 10}));
    assert(near(run(Operation::Divide, {"-5+10j", "1+2j"}).result, {3, 4}));
    assert(!run(Operation::Divide, {"1", "0"}).error.empty());
    assert(near(run(Operation::Series, {"3+4j", "3-4j"}).result, {6, 0}));
    assert(near(run(Operation::Parallel, {"10", "10"}).result, {5, 0}));
    assert(near(run(Operation::Parallel, {"10", "0"}).result, {0, 0}));
    assert(!run(Operation::Parallel, {"5j", "-5j"}).error.empty());
    assert(near(run(Operation::Convert, {"5∠90"}).result, {0, 5}));
    assert(near(run(Operation::Conjugate, {"3+4j"}).result, {3, -4}));
    assert(near(run(Operation::Reciprocal, {"2j"}).result, {0, -0.5}));
    assert(!run(Operation::Reciprocal, {"0"}).error.empty());
    assert(near(run(Operation::Power, {"3+4j"}, 2).result, {-7, 24}));
    assert(!run(Operation::Power, {"0"}, -1).error.empty());
    assert(!run(Operation::Power, {"1e300"}, 9).error.empty());
    assert(near(run(Operation::Root, {"-4"}, 2).result, {0, 2}));
    assert(!run(Operation::Root, {"4"}, 2.5).error.empty());
    assert(run(Operation::Root, {"8"}, 3).steps.find("k = 2") !=
           std::string::npos);
}

void testNetworks() {
    const std::array<Rectangular, 3> delta = {
        value("3∠60"), value("5.8∠70"), value("21∠88")};
    const NetworkSolution wye = solveDeltaToWye(delta, kDegrees);
    assert(wye.error.empty() && !wye.steps.empty());
    assert(near(wye.results[0], {0.8643497895638, 1.9655818312521}));
    const NetworkSolution back = solveWyeToDelta(wye.results, kDegrees);
    for (std::size_t i = 0; i < 3; ++i) assert(near(back.results[i], delta[i]));

    // Balanced angles cancel, but only to within rounding.
    assert(!solveDeltaToWye({value("7∠10"), value("7∠130"), value("7∠250")},
                            kDegrees).error.empty());
    assert(!solveWyeToDelta({value("1"), value("0"), value("2")}, kDegrees)
                .error.empty());
}
}

int main() {
    testParsing();
    testFormatting();
    testOperations();
    testNetworks();
    std::cout << "All solver tests passed.\n";
    return 0;
}
