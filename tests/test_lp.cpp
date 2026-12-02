#include "inferp.hpp"
#include <iostream>
#include <cmath>

// Tests for solveBounds() with hand-written truth-table rows.
// Atoms a and b; row k has a = bit 0 and b = bit 1:
//   row:  0  1  2  3
//   a:    0  1  0  1
//   b:    0  0  1  1

int passed = 0;  // number of checks that passed
int failed = 0;  // number of checks that failed

// Turns a text like "0101" into a list of 0s and 1s
vector<int> bits(const string& text) {
    vector<int> list;
    for (char ch : text) {
        list.push_back(ch == '1' ? 1 : 0);
    }
    return list;
}

// P(X | Z) from the two columns written as text
ProbRows prob(const string& xz, const string& z) {
    ProbRows p;
    p.xz = bits(xz);
    p.z = bits(z);
    return p;
}

// One constraint, e.g. con(prob("0101", "1111"), '=', 0.2) is P(a) = 0.2
Constraint con(const ProbRows& p, char rel, double value) {
    Constraint c;
    c.p = p;
    c.rel = rel;
    c.value = value;
    return c;
}

// One ratio constraint, e.g. ratio(P(a), '=', 2, P(-a)) is P(a) = 2 * P(-a)
Constraint ratio(const ProbRows& p, char rel, double factor, const ProbRows& q) {
    Constraint c = con(p, rel, factor);
    c.ratio = true;
    c.q = q;
    return c;
}

// Checks that the result is feasible with the expected min and max
void checkBounds(const string& name, const Bounds& b, double expMin, double expMax) {
    bool ok = b.feasible && fabs(b.min - expMin) < 1e-9 && fabs(b.max - expMax) < 1e-9;
    if (ok) {
        cout << "OK    " << name << " -> [" << b.min << ", " << b.max << "]" << endl;
        passed++;
    } else {
        cout << "FAIL  " << name << " -> ";
        if (b.feasible) {
            cout << "[" << b.min << ", " << b.max << "]";
        } else {
            cout << "no solution";
        }
        cout << " (expected [" << expMin << ", " << expMax << "])" << endl;
        failed++;
    }
}

// Checks that the result has no solution (NA in R)
void checkInfeasible(const string& name, const Bounds& b) {
    if (!b.feasible) {
        cout << "OK    " << name << " -> no solution" << endl;
        passed++;
    } else {
        cout << "FAIL  " << name << " -> [" << b.min << ", " << b.max << "]"
             << " (expected no solution)" << endl;
        failed++;
    }
}

int main() {
    // No constraints: P(a) can be anything
    checkBounds("P(a), no constraints",
                solveBounds(prob("0101", "1111"), {}), 0, 1);

    // Range: P(a*b) with P(a) = 0.2 -> [0, 0.2]
    checkBounds("P(a*b) with P(a)=0.2",
                solveBounds(prob("0001", "1111"),
                            {con(prob("0101", "1111"), '=', 0.2)}),
                0, 0.2);

    // Exact value: P(a*b) with P(a) = 0.3 and P(b|a) = 0.2 -> 0.06
    checkBounds("P(a*b) with P(a)=0.3, P(b|a)=0.2",
                solveBounds(prob("0001", "1111"),
                            {con(prob("0101", "1111"), '=', 0.3),
                             con(prob("0001", "0101"), '=', 0.2)}),
                0.06, 0.06);

    // Inequality: P(a) with P(-a) >= 0.3 -> [0, 0.7]
    checkBounds("P(a) with P(-a)>=0.3",
                solveBounds(prob("0101", "1111"),
                            {con(prob("1010", "1111"), '>', 0.3)}),
                0, 0.7);

    // Inequality the other way: P(a) with P(a) <= 0.4 -> [0, 0.4]
    checkBounds("P(a) with P(a)<=0.4",
                solveBounds(prob("0101", "1111"),
                            {con(prob("0101", "1111"), '<', 0.4)}),
                0, 0.4);

    // Conditional target: P(b|a) with P(a)=0.5 and P(a*b)=0.1 -> 0.2
    checkBounds("P(b|a) with P(a)=0.5, P(a*b)=0.1",
                solveBounds(prob("0001", "0101"),
                            {con(prob("0101", "1111"), '=', 0.5),
                             con(prob("0001", "1111"), '=', 0.1)}),
                0.2, 0.2);

    // Ratio: P(a) with P(a) = P(-a) -> 0.5
    checkBounds("P(a) with P(a)=P(-a)",
                solveBounds(prob("0101", "1111"),
                            {ratio(prob("0101", "1111"), '=', 1, prob("1010", "1111"))}),
                0.5, 0.5);

    // Ratio with a factor: P(a) with P(a) = 2 * P(-a) -> 2/3
    checkBounds("P(a) with P(a)=2*P(-a)",
                solveBounds(prob("0101", "1111"),
                            {ratio(prob("0101", "1111"), '=', 2, prob("1010", "1111"))}),
                2.0 / 3, 2.0 / 3);

    // Ratio inequality: P(a) with P(a) >= P(-a) -> [0.5, 1]
    checkBounds("P(a) with P(a)>=P(-a)",
                solveBounds(prob("0101", "1111"),
                            {ratio(prob("0101", "1111"), '>', 1, prob("1010", "1111"))}),
                0.5, 1);

    // Ratio with a condition: P(b|a) with P(b|a) = 3 * P(-b|a) -> 0.75
    checkBounds("P(b|a) with P(b|a)=3*P(-b|a)",
                solveBounds(prob("0001", "0101"),
                            {ratio(prob("0001", "0101"), '=', 3, prob("0100", "0101"))}),
                0.75, 0.75);

    // No solution: P(a | -a) with P(a) = 1 (the condition -a has probability 0)
    checkInfeasible("P(a|-a) with P(a)=1",
                    solveBounds(prob("0000", "1010"),
                                {con(prob("0101", "1111"), '=', 1)}));

    // No solution: contradictory data P(a) = 0.3 and P(a) = 0.6
    checkInfeasible("P(b) with P(a)=0.3, P(a)=0.6",
                    solveBounds(prob("0011", "1111"),
                                {con(prob("0101", "1111"), '=', 0.3),
                                 con(prob("0101", "1111"), '=', 0.6)}));

    cout << endl << passed << " checks passed, " << failed << " failed" << endl;
    return failed == 0 ? 0 : 1;  // non-zero exit code makes ctest report a failure
}
