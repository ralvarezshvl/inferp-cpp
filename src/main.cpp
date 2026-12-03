#include "inferp.hpp"
#include <iostream>
#include <cmath>

// One piece of data: P(event | cond) rel value
// or, if other is not empty, P(event | cond) rel value * P(other | cond)
struct Data {
    string event;
    string cond;
    char rel;      // '=', '<' (<=) or '>' (>=)
    double value;
    string other = "";
};

Bounds inferP(const string& event, const string& cond, const vector<Data>& data) {
    vector<string> sentences = {event, cond};
    for (const Data& d : data) {
        sentences.push_back(d.event);
        sentences.push_back(d.cond);
        sentences.push_back(d.other);
    }
    vector<string> atoms = findAtoms(sentences);

    ProbRows target = makeProbRows(event, cond, atoms);
    vector<Constraint> constraints;
    for (const Data& d : data) {
        Constraint c;
        c.p = makeProbRows(d.event, d.cond, atoms);
        c.rel = d.rel;
        c.value = d.value;
        if (d.other != "") {
            c.ratio = true;
            c.q = makeProbRows(d.other, d.cond, atoms);
        }
        constraints.push_back(c);
    }

    return solveBounds(target, constraints);
}

int different = 0;  // number of examples that do not match R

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
    if (!same) {
        different++;
    }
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

    // Ratio constraints: P(h | f & J) = P(s | f & J)
    show("P(-h | f & J) with P(-h + -s|f & J) = 1, P(-h & -s|f & J) = 0.1, P(h|f & J) = P(s|f & J)",
         inferP("-h", "f & J", {{"-h + -s", "f & J", '=', 1},
                                {"-h & -s", "f & J", '=', 0.1},
                                {"h", "f & J", '=', 1, "s"}}),
         0.55, 0.55);

    // Monty Hall with background I and the host choosing at random (a ratio constraint)
    vector<Data> montyI = {
        {"car1 + car2 + car3", "I", '=', 1},
        {"car1 & car2", "I", '=', 0}, {"car1 & car3", "I", '=', 0}, {"car2 & car3", "I", '=', 0},
        {"host1 & you1", "I", '=', 0}, {"host2 & you2", "I", '=', 0}, {"host3 & you3", "I", '=', 0},
        {"host1 & car1", "I", '=', 0}, {"host2 & car2", "I", '=', 0}, {"host3 & car3", "I", '=', 0},
        {"host1 & host2", "I", '=', 0}, {"host1 & host3", "I", '=', 0}, {"host2 & host3", "I", '=', 0},
        {"host1 + host2 + host3", "I", '=', 1},
        {"host2", "car1 & you1 & I", '=', 1, "host3"}
    };
    vector<Data> montyEqual = montyI;
    for (string c : {"car1", "car2", "car3"}) {
        montyEqual.push_back({c, "I", '=', 1.0 / 3});
        montyEqual.push_back({c, "you1 & I", '=', 1.0 / 3});
    }
    show("Monty Hall (ratio): P(car1 | you1 & host2 & I)",
         inferP("car1", "you1 & host2 & I", montyEqual), 1.0 / 3, 1.0 / 3);

    // Same, but the car is more likely behind door 1 (inequalities)
    vector<Data> montyUnequal = montyI;
    for (string cond : {"I", "you1 & I"}) {
        montyUnequal.push_back({"car1", cond, '>', 1.0 / 3 + 1.0 / 6});
        montyUnequal.push_back({"car2", cond, '=', 1.0 / 3});
        montyUnequal.push_back({"car3", cond, '<', 1.0 / 3 - 1.0 / 6});
    }
    show("Monty Hall (inequalities): P(car1 | you1 & host2 & I)",
         inferP("car1", "you1 & host2 & I", montyUnequal), 0.6, 1);

    // Monty Hall as in the documentation of inferP.R (equal probabilities as ratios)
    vector<Data> montyDoc = {
        {"car1 & car2", "I", '=', 0}, {"car1 & car3", "I", '=', 0}, {"car2 & car3", "I", '=', 0},
        {"car1 + car2 + car3", "I", '=', 1},
        {"host1 & host2", "I", '=', 0}, {"host1 & host3", "I", '=', 0}, {"host2 & host3", "I", '=', 0},
        {"host1 + host2 + host3", "I", '=', 1},
        {"host1", "you1 & I", '=', 0}, {"host2", "car2 & I", '=', 0}, {"host3", "car3 & I", '=', 0},
        {"car1", "I", '=', 1, "car2"}, {"car2", "I", '=', 1, "car3"},
        {"car1", "you1 & I", '=', 1, "car2"}, {"car2", "you1 & I", '=', 1, "car3"},
        {"host2", "you1 & car1 & I", '=', 1, "host3"}
    };
    show("Monty Hall (documentation): P(car2 | you1 & host3 & I)",
         inferP("car2", "you1 & host3 & I", montyDoc), 2.0 / 3, 2.0 / 3);

    // Examples from the documentation of inferP.R
    show("P(a | h) with P(-a | h) >= 0.2",
         inferP("a", "h", {{"-a", "h", '>', 0.2}}), 0, 0.8);
    show("P(a & b | h) with P(a|h) = 0.3, P(b|h) = 0.6",
         inferP("a & b", "h", {{"a", "h", '=', 0.3}, {"b", "h", '=', 0.6}}), 0, 0.3);
    show("P(a & b | h) with P(a|h) = 0.3, P(b | a & h) = 0.2",
         inferP("a & b", "h", {{"a", "h", '=', 0.3}, {"b", "a & h", '=', 0.2}}), 0.06, 0.06);
    show("Modus ponens: P(b | I) with P(a|I) = 1, P(a > b|I) = 1",
         inferP("b", "I", {{"a", "I", '=', 1}, {"a > b", "I", '=', 1}}), 1, 1);
    show("Cut rule: P(X + Y | I & J) with P(A & X|I) = 1, P(Y | A & J) = 1",
         inferP("X + Y", "I & J", {{"A & X", "I", '=', 1}, {"Y", "A & J", '=', 1}}), 1, 1);

    // Gregory's problem: urn with 3 red and 3 green balls, three draws without replacement.
    // Target: third ball red, given that at least one of the first two was red.
    vector<Data> gregory = {
        {"R1", "I", '=', 1.0 / 2}, {"G1", "I", '=', 1.0 / 2},
        {"R2", "R1 & I", '=', 2.0 / 5}, {"G2", "R1 & I", '=', 3.0 / 5}, {"R2", "G1 & I", '=', 3.0 / 5},
        {"R3", "R2 & R1 & I", '=', 1.0 / 4}, {"R3", "R2 & G1 & I", '=', 2.0 / 4},
        {"R3", "G2 & R1 & I", '=', 2.0 / 4}
    };
    string gregoryCond = "((R2 & G1) + (G2 & R1) + (R2 & R1)) & I";
    show("Gregory's problem",
         inferP("R3", gregoryCond, gregory), 0.357142857142857, 0.7);

    // Same, adding that a ball cannot be both red and green
    vector<Data> gregoryExclusive = gregory;
    gregoryExclusive.push_back({"R1 & G1", "I", '=', 0});
    gregoryExclusive.push_back({"R2 & G2", "I", '=', 0});
    show("Gregory's problem, red and green exclusive",
         inferP("R3", gregoryCond, gregoryExclusive), 0.4375, 0.4375);

    cout << endl << different << " examples different from R" << endl;
    return different == 0 ? 0 : 1;  // non-zero exit code makes ctest report a failure
}