#include "solver.h"

#include <cmath>
#include <functional>

namespace {
const double kPi = std::acos(-1.0);
const std::string kOhm = "Ω";

class Steps {
public:
    explicit Steps(const std::string& title) : text_(title + "\r\n") {}
    void section(const std::string& title) { text_ += title + "\r\n"; }
    void step(const std::string& title) {
        section("Step " + std::to_string(++count_) + ": " + title);
    }
    void line(const std::string& text) { text_ += "   " + text + "\r\n"; }
    const std::string& text() const { return text_; }

private:
    std::string text_;
    int count_ = 0;
};

std::string join(const std::vector<Operand>& operands,
                 const std::string& separator,
                 const std::function<std::string(const Operand&)>& textOf) {
    std::string result;
    for (const Operand& operand : operands) {
        if (!result.empty()) result += separator;
        result += textOf(operand);
    }
    return result;
}

std::string nameOf(const Operand& operand) { return operand.name; }

std::string signedNumber(double value, const NumberFormat& format) {
    const std::string text = numberText(value, format);
    return value < 0.0 ? "(" + text + ")" : text;
}

std::string signedAngle(double radians, const NumberFormat& format) {
    const std::string text = angleText(radians, format);
    return radians < 0.0 ? "(" + text + ")" : text;
}

double principalAngle(double radians) {
    const double result = std::remainder(radians, 2.0 * kPi);
    return result <= -kPi ? result + 2.0 * kPi : result;
}

void showInputs(Steps& steps, const std::vector<Operand>& operands,
                const NumberFormat& format, const std::string& unit) {
    steps.section("Given");
    for (const Operand& operand : operands) {
        const Rectangular& value = operand.input.value;
        steps.line(operand.name + " = " +
                   (operand.input.polar ? polarText(value, format, unit)
                                        : rectText(value, format, unit)));
    }
}

void showPolarToRect(Steps& steps, const std::string& name,
                     const Rectangular& value, const NumberFormat& format) {
    const std::string magnitude = numberText(std::abs(value), format);
    const std::string angle = "(" + angleText(std::arg(value), format) + ")";
    steps.line(name + ": real = " + magnitude + " × cos" + angle + " = " +
               numberText(value.real(), format));
    steps.line(name + ": imaginary = " + magnitude + " × sin" + angle + " = " +
               numberText(value.imag(), format));
}

void showRectToPolar(Steps& steps, const std::string& name,
                     const Rectangular& value, const NumberFormat& format) {
    steps.line("|" + name + "| = √(" + signedNumber(value.real(), format) +
               "² + " + signedNumber(value.imag(), format) + "²) = " +
               numberText(std::abs(value), format));
    steps.line("∠" + name + " = atan2(" + numberText(value.imag(), format) +
               ", " + numberText(value.real(), format) + ") = " +
               angleText(std::arg(value), format));
}

void convertToRect(Steps& steps, const std::vector<Operand>& operands,
                   const NumberFormat& format) {
    bool started = false;
    for (const Operand& operand : operands) {
        if (!operand.input.polar) continue;
        if (!started) steps.step("Convert polar values to rectangular form");
        started = true;
        showPolarToRect(steps, operand.name, operand.input.value, format);
    }
}

void convertToPolar(Steps& steps, const std::vector<Operand>& operands,
                    const NumberFormat& format) {
    bool started = false;
    for (const Operand& operand : operands) {
        if (operand.input.polar) continue;
        if (!started) steps.step("Convert rectangular values to polar form");
        started = true;
        showRectToPolar(steps, operand.name, operand.input.value, format);
    }
}

Solution failure(const std::string& error) {
    Solution solution;
    solution.error = error;
    return solution;
}

Solution finish(Steps& steps, const std::string& name, const Rectangular& value,
                const NumberFormat& format, const std::string& unit = "") {
    if (!std::isfinite(std::abs(value))) {
        return failure("The result is too large to represent");
    }
    Solution solution;
    solution.result = snapToZero(value, std::abs(value));
    steps.section("Result");
    steps.line(name + " = " + rectText(solution.result, format, unit));
    steps.line(name + " = " + polarText(solution.result, format, unit));
    solution.steps = steps.text();
    return solution;
}

Solution solveSum(Operation operation, const std::vector<Operand>& operands,
                  const NumberFormat& format) {
    const bool subtract = operation == Operation::Subtract;
    const bool series = operation == Operation::Series;
    const std::string unit = series ? kOhm : "";
    const std::string sign = subtract ? " - " : " + ";
    const std::string expression = join(operands, sign, nameOf);
    const std::string title = series ? "SERIES IMPEDANCE: "
                              : subtract ? "SUBTRACTION: "
                                         : "ADDITION: ";

    Steps steps(title + expression);
    showInputs(steps, operands, format, unit);
    convertToRect(steps, operands, format);

    Rectangular total = operands[0].input.value;
    double scale = std::abs(total);
    for (std::size_t i = 1; i < operands.size(); ++i) {
        const Rectangular& value = operands[i].input.value;
        total += subtract ? -value : value;
        scale += std::abs(value);
    }
    total = snapToZero(total, scale);

    const std::string verb = subtract ? "Subtract" : "Add";
    steps.step(verb + " the real parts");
    steps.line(join(operands, sign, [&](const Operand& operand) {
                   return signedNumber(operand.input.value.real(), format);
               }) + " = " + numberText(total.real(), format));
    steps.step(verb + " the imaginary parts");
    steps.line(join(operands, sign, [&](const Operand& operand) {
                   return signedNumber(operand.input.value.imag(), format);
               }) + " = " + numberText(total.imag(), format));
    return finish(steps, series ? "Zs" : expression, total, format, unit);
}

Solution solveProduct(Operation operation, const std::vector<Operand>& operands,
                      const NumberFormat& format) {
    const bool divide = operation == Operation::Divide;
    const std::string sign = divide ? " ÷ " : " × ";
    const std::string expression = join(operands, sign, nameOf);
    Steps steps((divide ? "DIVISION: " : "MULTIPLICATION: ") + expression);
    showInputs(steps, operands, format, "");
    convertToPolar(steps, operands, format);

    Rectangular total = operands[0].input.value;
    double angle = std::arg(total);
    for (std::size_t i = 1; i < operands.size(); ++i) {
        const Rectangular& value = operands[i].input.value;
        if (divide && std::abs(value) == 0.0) {
            return failure("Cannot divide by zero: " + operands[i].name + " is 0");
        }
        total = divide ? total / value : total * value;
        angle += divide ? -std::arg(value) : std::arg(value);
    }

    steps.step(divide ? "Divide the magnitudes" : "Multiply the magnitudes");
    steps.line(join(operands, sign, [&](const Operand& operand) {
                   return numberText(std::abs(operand.input.value), format);
               }) + " = " + numberText(std::abs(total), format));
    steps.step(divide ? "Subtract the angles" : "Add the angles");
    steps.line(join(operands, divide ? " - " : " + ",
                    [&](const Operand& operand) {
                        return signedAngle(std::arg(operand.input.value), format);
                    }) + " = " + angleText(angle, format));
    const double principal = principalAngle(angle);
    if (std::abs(principal - angle) > 1e-9) {
        steps.line("Same direction, within half a turn: " +
                   angleText(principal, format));
    }
    steps.step("Convert to rectangular form");
    showPolarToRect(steps, "Result", snapToZero(total, std::abs(total)), format);
    return finish(steps, expression, total, format);
}

Solution solveParallel(const std::vector<Operand>& operands,
                       const NumberFormat& format) {
    Steps steps("PARALLEL IMPEDANCE: " + join(operands, " || ", nameOf));
    showInputs(steps, operands, format, kOhm);
    for (const Operand& operand : operands) {
        if (std::abs(operand.input.value) == 0.0) {
            steps.step("Check for a short circuit");
            steps.line(operand.name + " is 0 Ω, so it shorts the others");
            return finish(steps, "Zp", Rectangular(), format, kOhm);
        }
    }

    steps.step("Find each admittance, Y = 1 / Z");
    Rectangular total;
    double scale = 0.0;
    for (const Operand& operand : operands) {
        const Rectangular admittance = 1.0 / operand.input.value;
        total += admittance;
        scale += std::abs(admittance);
        steps.line("1/" + operand.name + " = " +
                   rectText(admittance, format, "S"));
    }
    total = snapToZero(total, scale);
    steps.step("Add the admittances");
    steps.line("Y = " + rectText(total, format, "S"));
    if (std::abs(total) == 0.0) {
        return failure("The admittances cancel: this is an open circuit");
    }
    steps.step("Invert the total, Zp = 1 / Y");
    steps.line("Zp = 1 / (" + polarText(total, format, "S") + ")");
    return finish(steps, "Zp", 1.0 / total, format, kOhm);
}

Solution solvePower(const Operand& a, double n, const NumberFormat& format) {
    const Rectangular& value = a.input.value;
    const std::string power = signedNumber(n, format);
    if (std::abs(value) == 0.0 && n <= 0.0) {
        return failure("0 can only be raised to a positive power");
    }
    Steps steps("POWER: A^n with n = " + numberText(n, format));
    showInputs(steps, {a}, format, "");
    convertToPolar(steps, {a}, format);

    const double magnitude = std::pow(std::abs(value), n);
    const double angle = n * std::arg(value);
    if (!std::isfinite(magnitude)) {
        return failure("The result is too large to represent");
    }
    steps.step("Raise the magnitude to the power n");
    steps.line(numberText(std::abs(value), format) + "^" + power + " = " +
               numberText(magnitude, format));
    steps.step("Multiply the angle by n");
    steps.line(power + " × " + signedAngle(std::arg(value), format) + " = " +
               angleText(angle, format));
    return finish(steps, "A^n", std::polar(magnitude, angle), format);
}

Solution solveRoot(const Operand& a, double n, const NumberFormat& format) {
    if (n != std::floor(n) || n < 2.0 || n > 24.0) {
        return failure("For a root, n must be a whole number from 2 to 24");
    }
    const Rectangular& value = a.input.value;
    const int degree = static_cast<int>(n);
    Steps steps("ROOTS: n-th roots of A with n = " + std::to_string(degree));
    showInputs(steps, {a}, format, "");
    convertToPolar(steps, {a}, format);

    const double magnitude = std::pow(std::abs(value), 1.0 / n);
    const double first = std::arg(value) / n;
    steps.step("Take the root of the magnitude");
    steps.line(numberText(std::abs(value), format) + "^(1/" +
               std::to_string(degree) + ") = " + numberText(magnitude, format));
    steps.step("Divide the angle by n, then add k turns / n");
    steps.line("Angle = " + angleText(first, format) + " + k × " +
               angleText(2.0 * kPi / n, format));
    const int count = magnitude == 0.0 ? 1 : degree;
    for (int k = 0; k < count; ++k) {
        const Rectangular root = std::polar(magnitude, first + 2.0 * kPi * k / n);
        steps.line("k = " + std::to_string(k) + ":  " + rectText(root, format) +
                   "  =  " + polarText(root, format));
    }
    return finish(steps, "Principal root", std::polar(magnitude, first), format);
}

Solution solveSingle(Operation operation, const Operand& a,
                     const NumberFormat& format) {
    const Rectangular& value = a.input.value;
    if (operation == Operation::Conjugate) {
        Steps steps("CONJUGATE: A*");
        showInputs(steps, {a}, format, "");
        convertToRect(steps, {a}, format);
        steps.step("Change the sign of the imaginary part");
        steps.line("(" + rectText(value, format) + ")* = " +
                   rectText(std::conj(value), format));
        return finish(steps, "A*", std::conj(value), format);
    }
    if (operation == Operation::Reciprocal) {
        if (std::abs(value) == 0.0) return failure("0 has no reciprocal");
        Steps steps("RECIPROCAL: 1/A");
        showInputs(steps, {a}, format, "");
        convertToPolar(steps, {a}, format);
        steps.step("Invert the magnitude and change the sign of the angle");
        steps.line("1 / " + numberText(std::abs(value), format) + " = " +
                   numberText(1.0 / std::abs(value), format));
        steps.line("Angle = " + angleText(std::arg(1.0 / value), format));
        return finish(steps, "1/A", 1.0 / value, format);
    }

    const bool resolve = operation == Operation::Convert && a.input.polar;
    Steps steps(operation == Operation::MagnitudeAngle
                    ? "MAGNITUDE AND ANGLE OF A"
                    : resolve ? "POLAR TO RECTANGULAR" : "RECTANGULAR TO POLAR");
    showInputs(steps, {a}, format, "");
    convertToRect(steps, {a}, format);
    if (!resolve) {
        steps.step("Find the magnitude and angle");
        showRectToPolar(steps, "A", value, format);
    }
    return finish(steps, "A", value, format);
}

const std::array<std::string, 3> kDeltaNames = {"Zab", "Zbc", "Zca"};
const std::array<std::string, 3> kWyeNames = {"Za", "Zb", "Zc"};

NetworkSolution networkFailure(const std::string& error) {
    NetworkSolution solution;
    solution.error = error;
    return solution;
}

void showNetwork(Steps& steps, const std::string& title,
                 const std::array<std::string, 3>& names,
                 const std::array<Rectangular, 3>& values,
                 const NumberFormat& format) {
    steps.section(title);
    for (std::size_t i = 0; i < 3; ++i) {
        steps.line(names[i] + " = " + rectText(values[i], format, kOhm) + " = " +
                   polarText(values[i], format, kOhm));
    }
}

bool allFinite(const std::array<Rectangular, 3>& values) {
    for (const Rectangular& value : values) {
        if (!std::isfinite(std::abs(value))) return false;
    }
    return true;
}
}

bool usesManyOperands(Operation operation) {
    switch (operation) {
    case Operation::Add:
    case Operation::Subtract:
    case Operation::Multiply:
    case Operation::Divide:
    case Operation::Series:
    case Operation::Parallel:
        return true;
    default:
        return false;
    }
}

bool usesExponent(Operation operation) {
    return operation == Operation::Power || operation == Operation::Root;
}

Solution solve(Operation operation, const std::vector<Operand>& operands,
               double exponent, const NumberFormat& format) {
    if (operands.empty() || (usesManyOperands(operation) && operands.size() < 2)) {
        return failure("Enter the values first");
    }
    switch (operation) {
    case Operation::Add:
    case Operation::Subtract:
    case Operation::Series:
        return solveSum(operation, operands, format);
    case Operation::Multiply:
    case Operation::Divide:
        return solveProduct(operation, operands, format);
    case Operation::Parallel:
        return solveParallel(operands, format);
    case Operation::Power:
        return solvePower(operands[0], exponent, format);
    case Operation::Root:
        return solveRoot(operands[0], exponent, format);
    default:
        return solveSingle(operation, operands[0], format);
    }
}

NetworkSolution solveDeltaToWye(const std::array<Rectangular, 3>& delta,
                                const NumberFormat& format) {
    const Rectangular sum = delta[0] + delta[1] + delta[2];
    const double scale =
        std::abs(delta[0]) + std::abs(delta[1]) + std::abs(delta[2]);
    NetworkSolution solution;
    // The relative check catches sums that are zero apart from rounding.
    if (std::abs(sum) <= scale * 1e-14 ||
        !deltaToWye(delta[0], delta[1], delta[2], solution.results[0],
                    solution.results[1], solution.results[2])) {
        return networkFailure("Zab + Zbc + Zca is zero: no Wye equivalent");
    }
    if (!allFinite(solution.results)) {
        return networkFailure("The result is too large to represent");
    }

    Steps steps("DELTA → WYE");
    showNetwork(steps, "Given", kDeltaNames, delta, format);
    steps.step("Add the Delta impedances");
    steps.line("Sum = Zab + Zbc + Zca = " + rectText(sum, format, kOhm));
    // Each Wye impedance: product of the two Delta impedances at its bus.
    constexpr std::size_t pairs[3][2] = {{0, 2}, {0, 1}, {1, 2}};
    for (std::size_t i = 0; i < 3; ++i) {
        const std::size_t p = pairs[i][0];
        const std::size_t q = pairs[i][1];
        const std::string product = kDeltaNames[p] + " × " + kDeltaNames[q];
        steps.step(kWyeNames[i] + " = (" + product + ") / Sum");
        steps.line(product + " = " + rectText(delta[p] * delta[q], format, "Ω²"));
        steps.line(kWyeNames[i] + " = " +
                   rectText(solution.results[i], format, kOhm));
    }
    showNetwork(steps, "Result", kWyeNames, solution.results, format);
    solution.steps = steps.text();
    return solution;
}

NetworkSolution solveWyeToDelta(const std::array<Rectangular, 3>& wye,
                                const NumberFormat& format) {
    NetworkSolution solution;
    if (!wyeToDelta(wye[0], wye[1], wye[2], solution.results[0],
                    solution.results[1], solution.results[2])) {
        return networkFailure("A Wye impedance is zero: no Delta equivalent");
    }
    if (!allFinite(solution.results)) {
        return networkFailure("The result is too large to represent");
    }

    const Rectangular sum = wye[0] * wye[1] + wye[0] * wye[2] + wye[1] * wye[2];
    Steps steps("WYE → DELTA");
    showNetwork(steps, "Given", kWyeNames, wye, format);
    steps.step("Add the products of each pair");
    steps.line("N = Za×Zb + Za×Zc + Zb×Zc = " + rectText(sum, format, "Ω²"));
    // Each Delta impedance: N divided by the Wye impedance opposite it.
    constexpr std::size_t opposite[3] = {2, 0, 1};
    for (std::size_t i = 0; i < 3; ++i) {
        steps.step(kDeltaNames[i] + " = N / " + kWyeNames[opposite[i]]);
        steps.line(kDeltaNames[i] + " = " +
                   rectText(solution.results[i], format, kOhm));
    }
    showNetwork(steps, "Result", kDeltaNames, solution.results, format);
    solution.steps = steps.text();
    return solution;
}
