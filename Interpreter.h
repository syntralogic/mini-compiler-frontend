// Runs the three-address code.
#ifndef INTERPRETER_H
#define INTERPRETER_H

#include <cctype>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include "CodeGen.h"

class Interpreter {
    static const long MAX_STEPS = 100000;   // stops endless loops
    static const int MAX_OUTPUT = 200;      // printed lines

    std::map<std::string, long long> memory;

    bool read(const std::string& name, long long& result) {
        if (std::isdigit((unsigned char)name[0])) {
            result = std::atoll(name.c_str());
            return true;
        }
        std::map<std::string, long long>::const_iterator found = memory.find(name);
        if (found == memory.end()) return fail("Variable '" + name + "' has no value");
        result = found->second;
        return true;
    }

    bool fail(const std::string& message) {
        error = message;
        return false;
    }

    bool store(const std::string& name, long long value) {
        if (value > INT_MAX || value < INT_MIN) return fail("Integer overflow");
        memory[name] = value;
        return true;
    }

    bool calculate(const Instruction& i) {
        long long a = 0, b = 0;
        if (!read(i.left, a)) return false;
        if (i.kind == Instruction::UNARY) return store(i.dest, i.op == "-" ? -a : !a);
        if (!read(i.right, b)) return false;
        const std::string& op = i.op;
        if ((op == "/" || op == "%") && b == 0) return fail("Division by zero");
        long long r = op == "+" ? a + b : op == "-" ? a - b : op == "*" ? a * b
                    : op == "/" ? a / b : op == "%" ? a % b : op == "==" ? a == b
                    : op == "!=" ? a != b : op == "<" ? a < b : op == ">" ? a > b
                    : op == "<=" ? a <= b : a >= b;
        return store(i.dest, r);
    }

public:
    std::string error;
    int errorLine = 0;

    // Returns false on a runtime error.
    bool run(const std::vector<Instruction>& code) {
        std::map<std::string, size_t> labels;
        for (size_t i = 0; i < code.size(); i++)
            if (code[i].kind == Instruction::LABEL) labels[code[i].dest] = i;

        long steps = 0;
        int printed = 0;
        for (size_t pc = 0; pc < code.size(); pc++) {
            const Instruction& i = code[pc];
            errorLine = i.line;
            if (++steps > MAX_STEPS) return fail("Too many steps (endless loop?)");
            long long v = 0;
            if (i.kind == Instruction::COPY) {
                if (!read(i.left, v) || !store(i.dest, v)) return false;
            } else if (i.kind == Instruction::UNARY || i.kind == Instruction::BINARY) {
                if (!calculate(i)) return false;
            } else if (i.kind == Instruction::PRINT) {
                if (!read(i.left, v)) return false;
                if (++printed > MAX_OUTPUT) return fail("Too much output");
                std::cout << v << '\n';
            } else if (i.kind == Instruction::IF_FALSE) {
                if (!read(i.left, v)) return false;
                if (v == 0) pc = labels[i.dest];
            } else if (i.kind == Instruction::GOTO) {
                pc = labels[i.dest];
            }
        }
        return true;
    }
};

#endif
