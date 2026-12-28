// Mini Compiler Front-End: Lexer and Syntax Checker
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "DataStructures.h"
#include "Lexer.h"
#include "Parser.h"
#include "CodeGen.h"
#include "Interpreter.h"

using namespace std;

#define RESET   "\033[0m"
#define RED     "\033[91m"
#define GREEN   "\033[92m"
#define YELLOW  "\033[93m"
#define MAGENTA "\033[95m"
#define CYAN    "\033[96m"
#define BLUE    "\033[94m"

// Waits for the given milliseconds (used for animation).
void pause(int ms) {
    clock_t end = clock() + ms * CLOCKS_PER_SEC / 1000;
    while (clock() < end) {
    }
}

void loading(const char* text) {
    cout << GREEN << "\n" << text << " [" << flush;
    for (int i = 0; i < 20; i++) {
        cout << "#" << flush;
        pause(25);
    }
    cout << "] Done!\n" << RESET;
}

void showTitle() {
    const char* lines[] = {
        "  =======================================================",
        "     __  __ ___ _   _ ___",
        "    |  \\/  |_ _| \\ | |_ _|",
        "    | |\\/| || ||  \\| || |",
        "    | |  | || || |\\  || |",
        "    |_|  |_|___|_| \\_|___|   C O M P I L E R",
        "",
        "            Lexer  |  Syntax Checker  |  Parse Tree",
        "  ======================================================="
    };
    cout << CYAN << '\n';
    for (const char* line : lines) {
        cout << line << '\n' << flush;
        pause(70);
    }
    cout << RESET;
}

void heading(const char* text) {
    cout << MAGENTA << "\n--- " << text << " ---\n" << RESET;
}

// Each token type gets its own color.
const char* colorOf(TokenType type) {
    if (type == KEYWORD) return MAGENTA;
    if (type == IDENTIFIER) return CYAN;
    if (type == NUMBER) return YELLOW;
    if (type == OPERATOR) return GREEN;
    if (type == UNKNOWN) return RED;
    return BLUE;
}

// Big PASS or FAIL at the end.
void showResult(bool ok) {
    const char* pass[] = {
        "   ####    ###    ####   ####",
        "   #   #  #   #  #      #",
        "   ####   #####   ###    ###",
        "   #      #   #      #      #",
        "   #      #   #  ####   ####"};
    const char* failed[] = {
        "   #####   ###   #####  #",
        "   #      #   #    #    #",
        "   ####   #####    #    #",
        "   #      #   #    #    #",
        "   #      #   #  #####  #####"};
    cout << (ok ? GREEN : RED) << '\n';
    for (int i = 0; i < 5; i++) {
        cout << (ok ? pass[i] : failed[i]) << '\n' << flush;
        pause(90);
    }
    cout << (ok ? "\nRESULT: Code is valid. Great job!\n" : "\nRESULT: Code has errors. Fix and try again!\n") << RESET;
}

void showTokens(const vector<Token>& tokens) {
    heading("Tokens");
    cout << CYAN << left << setw(8) << "Line" << setw(14) << "Type" << "Text\n" << RESET;
    for (const Token& t : tokens) {
        if (t.type == END_OF_FILE) break;
        cout << colorOf(t.type) << setw(8) << t.line << setw(14) << typeName(t.type)
             << t.text << RESET << '\n' << flush;
        pause(20);
    }
    cout << right;
}

void showLine(const string& code, int number, int column = 0);

// Uses a stack to check that every bracket has a partner.
bool checkBrackets(const vector<Token>& tokens, const string& code) {
    Stack<Token> open;
    for (const Token& t : tokens) {
        if (t.text == "(" || t.text == "{") {
            open.push(t);
        } else if (t.text == ")" || t.text == "}") {
            string need = t.text == ")" ? "(" : "{";
            if (open.isEmpty() || open.top().text != need) {
                cout << RED << "Line " << t.line << ": '" << t.text << "' has no matching '" << need << "'\n" << RESET;
                showLine(code, t.line, t.column);
                return false;
            }
            open.pop();
        }
    }
    if (!open.isEmpty()) {
        cout << RED << "Line " << open.top().line << ": '" << open.top().text << "' is never closed\n" << RESET;
        showLine(code, open.top().line, open.top().column);
        return false;
    }
    cout << GREEN << "All brackets are balanced.\n" << RESET;
    return true;
}

// Prints one line of the source code, to show where the error is.
void showLine(const string& code, int number, int column) {
    istringstream input(code);
    string line;
    for (int i = 1; getline(input, line); i++) {
        if (i != number) continue;
        cout << YELLOW << "  " << number << " | " << line << '\n' << RESET;
        if (column < 1) continue;
        ostringstream prefix;
        prefix << "  " << number;
        string gap = string(prefix.str().size(), ' ') + " | ";
        for (int c = 0; c < column - 1; c++) gap += (c < (int)line.size() && line[c] == '\t') ? '\t' : ' ';
        cout << RED << gap << "^\n" << RESET;
    }
}

void showSymbols(const vector<Symbol>& symbols) {
    heading("Symbol Table");
    cout << CYAN << left << setw(14) << "Variable" << setw(20) << "Declared on line" << "Scope\n" << RESET;
    for (const Symbol& s : symbols) cout << setw(14) << s.unique << setw(20) << s.line << s.scope << '\n';
    cout << right;
}

void compile(const string& code) {
    loading("Step 1: Reading tokens");
    vector<Token> tokens = Lexer().tokenize(code);
    showTokens(tokens);

    heading("Lexical Check");
    int bad = 0;
    for (const Token& t : tokens) {
        if (t.type == UNKNOWN) {
            cout << RED << "Line " << t.line << ", column " << t.column << ": invalid token '" << t.text << "'\n" << RESET;
            showLine(code, t.line, t.column);
            bad++;
        }
    }
    if (bad == 0) cout << GREEN << "No invalid tokens.\n" << RESET;

    loading("Step 2: Matching brackets");
    heading("Bracket Check");
    bool balanced = checkBrackets(tokens, code);

    if (bad > 0 || !balanced) {
        showResult(false);
        return;
    }

    loading("Step 3: Parsing");
    heading("Syntax and Variable Check");
    Parser parser(tokens);
    TreeNode* tree = parser.parse();
    for (const Message& w : parser.warnings)
        cout << YELLOW << "Warning, line " << w.line << ", column " << w.column << ": " << w.text << '\n' << RESET;
    if (parser.hasError()) {
        for (const Message& e : parser.errors) {
            cout << RED << "Line " << e.line << ", column " << e.column << ": " << e.text << '\n' << RESET;
            showLine(code, e.line, e.column);
        }
        showResult(false);
    } else {
        cout << GREEN << "Syntax and variables are correct.\n" << RESET;
        heading("Parse Tree");
        tree->print();
        showSymbols(parser.symbols);
        heading("Three-Address Code");
        CodeGenerator generator;
        generator.generate(tree, parser.symbols);
        generator.print();
        heading("Program Output");
        Interpreter interpreter;
        bool ran = interpreter.run(generator.code);
        if (!ran) {
            cout << RED << "Runtime error, line " << interpreter.errorLine << ": " << interpreter.error << '\n' << RESET;
            showLine(code, interpreter.errorLine);
        }
        showResult(ran);
    }
    delete tree;
}

string typeCode() {
    cout << YELLOW << "Type your code. Write END on a new line to finish.\n" << RESET;
    string code, line;
    while (getline(cin, line) && line != "END") code += line + "\n";
    return code;
}

// Returns false if the file cannot be opened.
bool readFile(const string& name, string& code) {
    ifstream file(name.c_str());
    if (!file) return false;
    string line;
    code = "";
    while (getline(file, line)) code += line + "\n";
    return true;
}

int main() {
    system("");   // turns on colors in the Windows terminal
    showTitle();
    while (true) {
        heading("Main Menu");
        cout << GREEN << "1. Type code\n2. Load code from a file\n3. Run correct sample\n4. Run sample with error\n"
             << RED << "5. Exit\n" << YELLOW << "Choice: " << RESET;
        string choice, code;
        if (!getline(cin, choice) || choice == "5") break;
        if (choice == "1") {
            code = typeCode();
        } else if (choice == "2") {
            cout << YELLOW << "File name: " << RESET;
            string name;
            getline(cin, name);
            if (!readFile(name, code)) {
                cout << RED << "Cannot open that file.\n" << RESET;
                continue;
            }
        } else if (choice == "3") {
            code = "int x = 5;\nint y = (x + 3) * 2;\nif (y > 10) {\n    print y;\n} else {\n    print x;\n}\n";
            cout << '\n' << code;
        } else if (choice == "4") {
            code = "int a = 10\nprint a;\n";
            cout << '\n' << code;
        } else {
            cout << RED << "Please enter a number from 1 to 5.\n" << RESET;
            continue;
        }
        compile(code);
    }
    cout << GREEN << "Goodbye!\n" << RESET;
    return 0;
}
