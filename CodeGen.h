// Turns a correct parse tree into three-address code.
#ifndef CODEGEN_H
#define CODEGEN_H

#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "Parser.h"

struct Instruction {
    enum Kind { COPY, UNARY, BINARY, PRINT, IF_FALSE, GOTO, LABEL };
    Kind kind;
    std::string dest;   // variable or label
    std::string left;
    std::string op;
    std::string right;
    int line;           // source line, for runtime errors
};

class CodeGenerator {
    int temps = 0;    // t1, t2, ...
    int labels = 0;   // L1, L2, ...
    int line = 0;
    std::set<std::string> used;   // the program's own variable names

    static std::string name(char prefix, int number) {
        std::ostringstream out;
        out << prefix << number;
        return out.str();
    }

    std::string newTemp() {
        std::string temp;
        do temp = name('t', ++temps);
        while (used.count(temp));   // never overwrite a user variable
        return temp;
    }

    std::string newLabel() { return name('L', ++labels); }

    void emit(Instruction::Kind kind, const std::string& dest, const std::string& left = "",
              const std::string& op = "", const std::string& right = "") {
        code.push_back({kind, dest, left, op, right, line});
    }

    // && and || skip the right side when the left side already decides the result.
    std::string logical(const TreeNode* node) {
        bool isAnd = node->label == "&&";
        std::string result = newTemp();
        std::string no = newLabel();
        std::string end = newLabel();
        std::string left = value(node->children[0]);
        if (isAnd) {
            emit(Instruction::IF_FALSE, no, left);
        } else {
            std::string tryRight = newLabel();
            emit(Instruction::IF_FALSE, tryRight, left);
            emit(Instruction::COPY, result, "1");
            emit(Instruction::GOTO, end);
            emit(Instruction::LABEL, tryRight);
        }
        std::string right = value(node->children[1]);
        emit(Instruction::IF_FALSE, no, right);
        emit(Instruction::COPY, result, "1");
        emit(Instruction::GOTO, end);
        emit(Instruction::LABEL, no);
        emit(Instruction::COPY, result, "0");
        emit(Instruction::LABEL, end);
        return result;
    }

    // Returns the name that holds the result of an expression.
    std::string value(const TreeNode* node) {
        if (node->children.empty()) return node->label;   // number or variable
        line = node->line;
        if (node->label == "&&" || node->label == "||") return logical(node);
        std::string left = value(node->children[0]);
        if (node->children.size() == 1) {   // unary - or !
            std::string result = newTemp();
            line = node->line;
            emit(Instruction::UNARY, result, left, node->label);
            return result;
        }
        std::string right = value(node->children[1]);
        std::string result = newTemp();
        line = node->line;
        emit(Instruction::BINARY, result, left, node->label, right);
        return result;
    }

    void statement(const TreeNode* node) {
        const std::string& kind = node->label;
        line = node->line;
        if (kind == "Program" || kind == "Block" || kind == "Else") {
            for (const TreeNode* child : node->children) statement(child);
        } else if (kind == "Declaration" || kind == "Assignment") {
            if (node->children.size() == 2) {
                std::string result = value(node->children[1]);
                emit(Instruction::COPY, node->children[0]->label, result);
            }
        } else if (kind == "Print") {
            std::string result = value(node->children[0]);
            emit(Instruction::PRINT, "", result);
        } else if (kind == "If") {
            std::string condition = value(node->children[0]);
            std::string skip = newLabel();
            emit(Instruction::IF_FALSE, skip, condition);
            statement(node->children[1]);
            if (node->children.size() == 3) {   // has else
                std::string end = newLabel();
                emit(Instruction::GOTO, end);
                emit(Instruction::LABEL, skip);
                statement(node->children[2]);
                emit(Instruction::LABEL, end);
            } else {
                emit(Instruction::LABEL, skip);
            }
        } else if (kind == "While") {
            std::string start = newLabel();
            std::string end = newLabel();
            emit(Instruction::LABEL, start);
            std::string condition = value(node->children[0]);
            emit(Instruction::IF_FALSE, end, condition);
            statement(node->children[1]);
            emit(Instruction::GOTO, start);
            emit(Instruction::LABEL, end);
        }
    }

public:
    std::vector<Instruction> code;

    void generate(const TreeNode* tree, const std::vector<Symbol>& symbols) {
        for (const Symbol& s : symbols) used.insert(s.unique);
        statement(tree);
    }

    void print() const {
        for (const Instruction& i : code) {
            if (i.kind == Instruction::LABEL) { std::cout << i.dest << ":\n"; continue; }
            std::cout << "    ";
            if (i.kind == Instruction::COPY) std::cout << i.dest << " = " << i.left;
            else if (i.kind == Instruction::UNARY) std::cout << i.dest << " = " << i.op << i.left;
            else if (i.kind == Instruction::BINARY) std::cout << i.dest << " = " << i.left << " " << i.op << " " << i.right;
            else if (i.kind == Instruction::PRINT) std::cout << "print " << i.left;
            else if (i.kind == Instruction::IF_FALSE) std::cout << "ifFalse " << i.left << " goto " << i.dest;
            else std::cout << "goto " << i.dest;
            std::cout << '\n';
        }
    }
};

#endif
