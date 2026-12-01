#include "inferp.hpp"
#include <cctype>
#include <iostream>
#include <cstdlib>
#include <algorithm>

// Everything the reader needs while reading one sentence
struct Reader {
    string text;           // the sentence, e.g. "a * -b"
    int pos;               // position of the next character to read
    vector<string> atoms;  // sorted list of atoms
    int row;               // truth-table row we are evaluating
};

// True if we have read the whole sentence
bool atEnd(const Reader& r) {
    return r.pos >= (int)r.text.size();
}

// The character we are looking at now
char current(const Reader& r) {
    return r.text[r.pos];
}

// Moves forward until the next character that is not a space
void skipSpaces(Reader& r) {
    while (!atEnd(r) && current(r) == ' ') {
        r.pos++;
    }
}

// Reads an atom name made of letters, digits and '_', e.g. "a", "car1", "I"
string readName(Reader& r) {
    string name = "";
    while (!atEnd(r) && (isalnum(current(r)) || current(r) == '_')) {
        name += current(r);
        r.pos++;
    }
    return name;
}

// Prints an error message and stops the program
void stopWithError(const Reader& r, const string& message) {
    cerr << "Error in \"" << r.text << "\" at position " << r.pos << ": " << message << endl;
    exit(1);
}

// True if the atom is true in the current row (atom i is true if bit i of row is 1)
bool atomValue(const Reader& r, const string& name) {
    for (int i = 0; i < (int)r.atoms.size(); i++) {
        if (r.atoms[i] == name) {
            return (r.row >> i) & 1;
        }
    }
    stopWithError(r, "unknown atom '" + name + "'");
    return false;
}

bool readSentence(Reader& r);  // announced here, written in part 2.3

// Reads the strongest level: an atom, a NOT (-) or a sentence in parentheses
bool readBasic(Reader& r) {
    skipSpaces(r);
    if (atEnd(r)) {
        stopWithError(r, "the sentence ends too early");
    }

    // NOT: "-a" is true when "a" is false
    if (current(r) == '-') {
        r.pos++;
        return !readBasic(r);
    }

    // Parentheses: "(a + b)" is read as a whole sentence
    if (current(r) == '(') {
        r.pos++;
        bool value = readSentence(r);
        skipSpaces(r);
        if (atEnd(r) || current(r) != ')') {
            stopWithError(r, "missing ')'");
        }
        r.pos++;
        return value;
    }

    // Atom: a name like "a" or "car1"
    if (isalpha(current(r))) {
        string name = readName(r);
        return atomValue(r, name);
    }

    stopWithError(r, string("unexpected character '") + current(r) + "'");
    return false;
}

// Level 2: AND with '*', e.g. "a * b"
bool readAnd(Reader& r) {
    bool value = readBasic(r);
    skipSpaces(r);
    while (!atEnd(r) && current(r) == '*') {
        r.pos++;
        bool right = readBasic(r);
        value = value && right;
        skipSpaces(r);
    }
    return value;
}

// Level 3: OR with '+', e.g. "a + b"
bool readOr(Reader& r) {
    bool value = readAnd(r);
    skipSpaces(r);
    while (!atEnd(r) && current(r) == '+') {
        r.pos++;
        bool right = readAnd(r);
        value = value || right;
        skipSpaces(r);
    }
    return value;
}

// Level 4: IF-THEN with '>', e.g. "a > b" (false only when a is true and b is false)
bool readIf(Reader& r) {
    bool value = readOr(r);
    skipSpaces(r);
    while (!atEnd(r) && current(r) == '>') {
        r.pos++;
        bool right = readOr(r);
        value = !value || right;
        skipSpaces(r);
    }
    return value;
}

// Level 5, the weakest: AND with '&', e.g. "a & b"
bool readSentence(Reader& r) {
    bool value = readIf(r);
    skipSpaces(r);
    while (!atEnd(r) && current(r) == '&') {
        r.pos++;
        bool right = readIf(r);
        value = value && right;
        skipSpaces(r);
    }
    return value;
}

// Evaluates a whole sentence in one row of the truth table: true or false
bool evaluate(const string& text, const vector<string>& atoms, int row) {
    Reader r;
    r.text = text;
    r.pos = 0;
    r.atoms = atoms;
    r.row = row;

    bool value = readSentence(r);
    skipSpaces(r);
    if (!atEnd(r)) {
        stopWithError(r, string("unexpected character '") + current(r) + "'");
    }
    return value;
}

// True if the name is already in the list
bool contains(const vector<string>& list, const string& name) {
    for (const string& item : list) {
        if (item == name) {
            return true;
        }
    }
    return false;
}

// Person A: sorted list of atoms in the expressions
vector<string> findAtoms(const vector<string>& expressions) {
    vector<string> atoms;
    for (const string& sentence : expressions) {
        Reader r;
        r.text = sentence;
        r.pos = 0;
        while (!atEnd(r)) {
            if (isalpha(current(r))) {
                string name = readName(r);
                if (!contains(atoms, name)) {
                    atoms.push_back(name);
                }
            } else {
                r.pos++;
            }
        }
    }
    sort(atoms.begin(), atoms.end());
    return atoms;
}

// Person A: P(event | cond) as truth-table rows (an empty cond means "always true")
ProbRows makeProbRows(const string& event, const string& cond, const vector<string>& atoms) {
    if (atoms.size() > 20) {
        cerr << "Error: too many atoms (" << atoms.size() << "), the maximum is 20" << endl;
        exit(1);
    }

    ProbRows result;
    int numRows = 1 << atoms.size();  // 2 to the power of the number of atoms
    for (int row = 0; row < numRows; row++) {
        bool condTrue = true;
        if (cond != "") {
            condTrue = evaluate(cond, atoms, row);
        }
        bool eventTrue = evaluate(event, atoms, row);

        result.z.push_back(condTrue ? 1 : 0);
        result.xz.push_back(eventTrue && condTrue ? 1 : 0);
    }
    return result;
}