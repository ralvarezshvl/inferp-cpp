#include "inferp.hpp"
#include <iostream>
#include <cmath>

struct Data {
    string event;
    string cond;
    char rel;      // '=', '<' (<=) or '>' (>=)
    double value;
};

Bounds inferP(const string& event, const string& cond, const vector<Data>& data) {
    vector<string> sentences = {event, cond};
    for (const Data& d : data) {
        sentences.push_back(d.event);
        sentences.push_back(d.cond);
    }
    vector<string> atoms = findAtoms(sentences);

    ProbRows target = makeProbRows(event, cond, atoms);
    vector<Constraint> constraints;
    for (const Data& d : data) {
        Constraint c;
        c.p = makeProbRows(d.event, d.cond, atoms);
        c.rel = d.rel;
        c.value = d.value;
        constraints.push_back(c);
    }

    return solveBounds(target, constraints);
}

void show(const string& name, const Bounds& b, double rMin, double rMax) {
    cout << name << "\n    C++: ";
    if (b.feasible) {
        cout << "[" << b.min << ", " << b.max << "]";
    } else {
        cout << "NA (no solution)";
    }
    cout << "    expected: ";
    if (isnan(rMin)) {
        cout << "NA";
    } else {
        cout << "[" << rMin << ", " << rMax << "]";
    }

    bool same = (!b.feasible && isnan(rMin)) ||
                (b.feasible && fabs(b.min - rMin) < 1e-6 && fabs(b.max - rMax) < 1e-6);
    cout << (same ? "    OK" : "    DIFFERENT") << endl;
}

int main() {
    double NA = NAN;

    show("P(x)",
         inferP("x", "", {}), 0, 1);
    show("P(x) with P(x) >= 0.3",
         inferP("x", "", {{"x", "", '>', 0.3}}), 0.3, 1);
    show("P(x) with P(-x) = 0.5",
         inferP("x", "", {{"-x", "", '=', 0.5}}), 0.5, 0.5);
    show("P(x | I) with P(-x | I) >= 0.3",
         inferP("x", "I", {{"-x", "I", '>', 0.3}}), 0, 0.7);
    show("P(x + y | I) with P(x|I) = 0.3, P(y|I) = 0.5, P(x & y|I) = 0.1",
         inferP("x + y", "I", {{"x", "I", '=', 0.3}, {"y", "I", '=', 0.5}, {"x & y", "I", '=', 0.1}}),
         0.7, 0.7);
    show("P(x | a & b) with P(x|a) = 0.5, P(x|b) = 0.3",
         inferP("x", "a & b", {{"x", "a", '=', 0.5}, {"x", "b", '=', 0.3}}), 0, 1);
    show("P(a & b | z) with P(a | b & z) = 1/2, P(b|z) = 0.3",
         inferP("a & b", "z", {{"a", "b & z", '=', 1.0 / 2}, {"b", "z", '=', 0.3}}), 0.15, 0.15);
    show("P(a | b & z) with P(a & b|z) = 0.15, P(b|z) = 0.3",
         inferP("a", "b & z", {{"a & b", "z", '=', 0.15}, {"b", "z", '=', 0.3}}), 0.5, 0.5);
    show("P(x | -x & I) with P(x|I) = 1",
         inferP("x", "-x & I", {{"x", "I", '=', 1}}), NA, NA);
    show("P(x | y & I) with P(x|I) = 1",
         inferP("x", "y & I", {{"x", "I", '=', 1}}), 1, 1);

    // Monty Hall: c = car behind door i, y = you choose door i, h = host opens door i
    vector<Data> monty = {
        {"c1 + c2 + c3", "", '=', 1},
        {"c1 & c2", "", '=', 0}, {"c1 & c3", "", '=', 0}, {"c2 & c3", "", '=', 0},
        {"h1 & y1", "", '=', 0}, {"h2 & y2", "", '=', 0}, {"h3 & y3", "", '=', 0},
        {"h1 & c1", "", '=', 0}, {"h2 & c2", "", '=', 0}, {"h3 & c3", "", '=', 0},
        {"h1 & h2", "", '=', 0}, {"h1 & h3", "", '=', 0}, {"h2 & h3", "", '=', 0},
        {"h1 + h2 + h3", "", '=', 1},
        {"h2", "c1 & y1", '=', 0.5}, {"h3", "c1 & y1", '=', 0.5},
        {"c1", "", '=', 1.0 / 3}, {"c2", "", '=', 1.0 / 3}, {"c3", "", '=', 1.0 / 3},
        {"c1", "y1", '=', 1.0 / 3}, {"c2", "y1", '=', 1.0 / 3}, {"c3", "y1", '=', 1.0 / 3}
    };
    show("Monty Hall: P(car behind 1 | you chose 1, host opened 2)",
         inferP("c1", "y1 & h2", monty), 1.0 / 3, 1.0 / 3);
    show("Monty Hall: P(car behind 3 | you chose 1, host opened 2)",
         inferP("c3", "y1 & h2", monty), 2.0 / 3, 2.0 / 3);
    return 0;
}