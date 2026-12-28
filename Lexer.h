// Lexer: breaks source code into tokens.
#ifndef LEXER_H
#define LEXER_H

#include <cctype>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include "DataStructures.h"

enum TokenType { KEYWORD, IDENTIFIER, NUMBER, OPERATOR, SYMBOL, UNKNOWN, END_OF_FILE };

struct Token {
    TokenType type;
    std::string text;
    int line;
    int column;
};

inline const char* typeName(TokenType type) {
    const char* names[] = {"Keyword", "Identifier", "Number", "Operator", "Symbol", "Unknown", "End"};
    return names[type];
}

class Lexer {
    static bool isKeyword(const std::string& w) {
        return w == "int" || w == "print" || w == "if" || w == "else" || w == "while";
    }

public:
    // Reads the code one character at a time.
    std::vector<Token> tokenize(const std::string& code) const {
        std::vector<Token> tokens;
        int line = 1;
        size_t i = 0;
        size_t lineStart = 0;
        while (i < code.size()) {
            unsigned char c = code[i];
            if (c == '\n') { line++; i++; lineStart = i; continue; }
            if (std::isspace(c)) { i++; continue; }
            if (c == '/' && i + 1 < code.size() && code[i + 1] == '/') {   // comment
                while (i < code.size() && code[i] != '\n') i++;
                continue;
            }
            size_t start = i;
            TokenType type;
            if (std::isalpha(c) || c == '_') {
                while (i < code.size() && (std::isalnum((unsigned char)code[i]) || code[i] == '_')) i++;
                type = isKeyword(code.substr(start, i - start)) ? KEYWORD : IDENTIFIER;
            } else if (std::isdigit(c)) {
                type = NUMBER;
                while (i < code.size() && (std::isalnum((unsigned char)code[i]) || code[i] == '_')) {
                    if (!std::isdigit((unsigned char)code[i])) type = UNKNOWN;   // like 12ab
                    i++;
                }
            } else if ((c == '&' || c == '|') && i + 1 < code.size() && code[i + 1] == code[i]) {
                type = OPERATOR;   // && or ||
                i += 2;
            } else if (std::string("+-*/%=<>!").find(code[i]) != std::string::npos) {
                type = OPERATOR;
                i++;
                if (i < code.size() && code[i] == '=' && std::string("=<>!").find(code[start]) != std::string::npos) i++;
            } else {
                type = std::string("(){};").find(code[i]) != std::string::npos ? SYMBOL : UNKNOWN;
                i++;
            }
            tokens.push_back({type, code.substr(start, i - start), line, int(start - lineStart) + 1});
        }
        tokens.push_back({END_OF_FILE, "end of code", line, int(i - lineStart) + 1});
        return tokens;
    }
};

#endif
