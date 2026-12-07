// Reads a command file (INC, REM, SUC, PRE, IMP) and runs each command on a
// van Emde Boas tree of 32-bit keys.
// Usage: ./programa input.in   (reads stdin if no argument is given)

#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "veb.h"

static void trim_end(std::string& line) {
    while (!line.empty() &&
           (line.back() == '\r' || line.back() == ' ' || line.back() == '\t'))
        line.pop_back();
}

static void execute(Veb* root, const std::string& line, std::ostream& out) {
    std::istringstream ss(line);
    std::string command;
    if (!(ss >> command)) return;

    if (command == "IMP") {
        out << line << '\n';
        veb_print(root, out);
        return;
    }

    long long n;
    if (!(ss >> n) || n < 0 || n > 4294967295LL) return;
    uint32_t x = (uint32_t)n;

    if (command == "INC") {
        veb_inc(root, x);
    } else if (command == "REM") {
        veb_rem(root, x);
    } else if (command == "SUC") {
        out << line << '\n';
        uint32_t r;
        if (veb_successor(root, x, r)) out << r << '\n';
        else out << "inf\n";
    } else if (command == "PRE") {
        out << line << '\n';
        uint32_t r;
        if (veb_predecessor(root, x, r)) out << r << '\n';
        else out << "-inf\n";
    }
}

int main(int argc, char* argv[]) {
    std::ifstream file;
    if (argc > 1) {
        file.open(argv[1]);
        if (!file) {
            std::cerr << "Could not open " << argv[1] << '\n';
            return 1;
        }
    }
    std::istream& in = (argc > 1) ? static_cast<std::istream&>(file) : std::cin;

    std::ios::sync_with_stdio(false);

    Veb* root = veb_create(32);

    std::string line;
    while (std::getline(in, line)) {
        trim_end(line);
        execute(root, line, std::cout);
    }

    veb_destroy(root);
    return 0;
}
