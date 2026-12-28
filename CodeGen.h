// Turns a correct parse tree into three-address code.
#ifndef CODEGEN_H
#define CODEGEN_H

#include <iostream>
#include <sstream>
#include <string>
#include "Parser.h"

class CodeGenerator {
    int temps = 0;    // t1, t2, ...
    int labels = 0;   // L1, L2, ...

    static std::string name(char prefix, int number) {
        std::ostringstream out;
        out << prefix << number;
        return out.str();
    }

    // Returns the name that holds the result of an expression.
    std::string value(const TreeNode* node) {
        if (node->children.empty()) return node->label;   // number or variable
        std::string left = value(node->children[0]);
        if (node->children.size() == 1) {   // unary - or !
            std::string result = name('t', ++temps);
            std::cout << "    " << result << " = " << node->label << left << '\n';
            return result;
        }
        std::string right = value(node->children[1]);
        std::string temp = name('t', ++temps);
        std::cout << "    " << temp << " = " << left << " " << node->label << " " << right << '\n';
        return temp;
    }

public:
    void generate(const TreeNode* node) {
        const std::string& kind = node->label;
        if (kind == "Program" || kind == "Block" || kind == "Else") {
            for (const TreeNode* child : node->children) generate(child);
        } else if (kind == "Declaration" || kind == "Assignment") {
            if (node->children.size() == 2) {
                std::string result = value(node->children[1]);
                std::cout << "    " << node->children[0]->label << " = " << result << '\n';
            }
        } else if (kind == "Print") {
            std::string result = value(node->children[0]);
            std::cout << "    print " << result << '\n';
        } else if (kind == "If") {
            std::string condition = value(node->children[0]);
            std::string skip = name('L', ++labels);
            std::cout << "    ifFalse " << condition << " goto " << skip << '\n';
            generate(node->children[1]);
            if (node->children.size() == 3) {   // has else
                std::string end = name('L', ++labels);
                std::cout << "    goto " << end << '\n' << skip << ":\n";
                generate(node->children[2]);
                std::cout << end << ":\n";
            } else {
                std::cout << skip << ":\n";
            }
        } else if (kind == "While") {
            std::string start = name('L', ++labels);
            std::string end = name('L', ++labels);
            std::cout << start << ":\n";
            std::string condition = value(node->children[0]);
            std::cout << "    ifFalse " << condition << " goto " << end << '\n';
            generate(node->children[1]);
            std::cout << "    goto " << start << '\n' << end << ":\n";
        }
    }
};

#endif
