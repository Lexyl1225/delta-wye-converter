#pragma once

// Calculations with their worked steps. Nothing here depends on the GUI.

#include "complex_text.h"

#include <array>
#include <string>
#include <vector>

enum class Operation {
    Add, Subtract, Multiply, Divide, Series, Parallel,
    Convert, MagnitudeAngle, Conjugate, Reciprocal, Power, Root
};

struct Operand {
    std::string name;
    ParsedComplex input;
};

struct Solution {
    std::string error;  // empty on success
    Rectangular result;
    std::string steps;
};

struct NetworkSolution {
    std::string error;  // empty on success
    std::array<Rectangular, 3> results;
    std::string steps;
};

// Operations that take B and any further values; the others use only A.
bool usesManyOperands(Operation operation);
bool usesExponent(Operation operation);

// The exponent is the power or the root's degree; other operations ignore it.
Solution solve(Operation operation, const std::vector<Operand>& operands,
               double exponent, const NumberFormat& format);

// Inputs Zab, Zbc, Zca; results Za, Zb, Zc.
NetworkSolution solveDeltaToWye(const std::array<Rectangular, 3>& delta,
                                const NumberFormat& format);
// Inputs Za, Zb, Zc; results Zab, Zbc, Zca.
NetworkSolution solveWyeToDelta(const std::array<Rectangular, 3>& wye,
                                const NumberFormat& format);
