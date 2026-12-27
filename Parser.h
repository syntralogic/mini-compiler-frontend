// Parser: checks the grammar and builds a parse tree.
#ifndef PARSER_H
#define PARSER_H

#include <iostream>
#include <string>
#include <vector>
#include "DataStructures.h"
#include "Lexer.h"

struct TreeNode {
    std::string label;
    std::vector<TreeNode*> children;

    TreeNode(const std::string& text) : label(text) {}
    ~TreeNode() { for (TreeNode* child : children) delete child; }
    TreeNode(const TreeNode&) = delete;
    TreeNode& operator=(const TreeNode&) = delete;

    TreeNode* add(TreeNode* child) { children.push_back(child); return child; }

    void print(const std::string& indent = "", bool last = true, bool root = true) const {
        std::cout << indent << (root ? "" : (last ? "\\-- " : "|-- ")) << label << '\n';
        std::string next = indent + (root ? "" : (last ? "    " : "|   "));
        for (size_t i = 0; i < children.size(); i++)
            children[i]->print(next, i + 1 == children.size(), false);
    }
};

// One row of the symbol table.
struct Symbol {
    std::string name;
    int line;   // where it was declared
};

/* Grammar
   program   -> statement*
   statement -> "int" ID ["=" expr] ";" | ID "=" expr ";" | "print" expr ";"
              | "if" "(" condition ")" block ["else" block]
              | "while" "(" condition ")" block
   block     -> "{" statement* "}"
   condition -> expr [ (== != < > <= >=) expr ]
   expr      -> term  { (+ -) term }
   term      -> factor { (* /) factor }
   factor    -> NUMBER | ID | "(" expr ")"
*/
class Parser {
    Queue<Token> tokens;
    std::string error;
    int depth = 0;   // stops very deep nesting

    bool isDeclared(const std::string& name) const {
        for (const Symbol& s : symbols)
            if (s.name == name) return true;
        return false;
    }

    // Saves an error about the meaning of a variable (only the first error).
    void report(const Token& t, const std::string& message) {
        if (!error.empty()) return;
        error = "Variable '" + t.text + "' " + message;
        errorLine = t.line;
    }

    Token peek() const { return tokens.front(); }

    Token take() {
        Token t = tokens.front();
        if (t.type != END_OF_FILE) tokens.dequeue();   // the end token stays
        return t;
    }

    // Saves only the first error.
    void fail(const std::string& expected) {
        if (!error.empty()) return;
        Token t = peek();
        error = "Expected " + expected + " but found '" + t.text + "'";
        errorLine = t.line;
    }

    void expect(const std::string& text) {
        if (peek().text == text) take();
        else fail("'" + text + "'");
    }

    TreeNode* statement() {
        Token t = peek();
        if (t.text == "int") {
            take();
            TreeNode* node = new TreeNode("Declaration");
            Token name = peek();
            if (name.type == IDENTIFIER) node->add(new TreeNode(take().text));
            else fail("a variable name");
            if (error.empty() && isDeclared(name.text)) report(name, "is declared twice");
            if (error.empty() && peek().text == "=") {
                take();
                node->add(expression());
            }
            if (error.empty()) expect(";");
            if (error.empty()) symbols.push_back({name.text, name.line});
            return node;
        }
        if (t.type == IDENTIFIER) {
            if (!isDeclared(t.text)) report(t, "is not declared");
            TreeNode* node = new TreeNode("Assignment");
            node->add(new TreeNode(take().text));
            expect("=");
            if (error.empty()) node->add(expression());
            if (error.empty()) expect(";");
            return node;
        }
        if (t.text == "print") {
            take();
            TreeNode* node = new TreeNode("Print");
            node->add(expression());
            if (error.empty()) expect(";");
            return node;
        }
        if (t.text == "if" || t.text == "while") {
            take();
            TreeNode* node = new TreeNode(t.text == "if" ? "If" : "While");
            expect("(");
            if (error.empty()) node->add(condition());
            if (error.empty()) expect(")");
            if (error.empty()) node->add(block());
            if (error.empty() && t.text == "if" && peek().text == "else") {
                take();
                node->add(new TreeNode("Else"))->add(block());
            }
            return node;
        }
        fail("a statement");
        return new TreeNode("Error");
    }

    TreeNode* block() {
        TreeNode* node = new TreeNode("Block");
        if (++depth > 100) fail("less nesting");
        if (error.empty()) expect("{");
        while (error.empty() && peek().text != "}" && peek().type != END_OF_FILE)
            node->add(statement());
        if (error.empty()) expect("}");
        depth--;
        return node;
    }

    TreeNode* condition() {
        TreeNode* left = expression();
        std::string op = peek().text;
        if (error.empty() && (op == "==" || op == "!=" || op == "<" || op == ">" || op == "<=" || op == ">=")) {
            take();
            TreeNode* node = new TreeNode(op);
            node->add(left);
            node->add(expression());
            return node;
        }
        return left;
    }

    TreeNode* expression() {
        TreeNode* left = term();
        int count = 0;
        while (error.empty() && (peek().text == "+" || peek().text == "-")) {
            if (++count > 100) { fail("a shorter expression"); break; }
            TreeNode* node = new TreeNode(take().text);
            node->add(left);
            node->add(term());
            left = node;
        }
        return left;
    }

    TreeNode* term() {
        TreeNode* left = factor();
        int count = 0;
        while (error.empty() && (peek().text == "*" || peek().text == "/")) {
            if (++count > 100) { fail("a shorter expression"); break; }
            TreeNode* node = new TreeNode(take().text);
            node->add(left);
            node->add(factor());
            left = node;
        }
        return left;
    }

    TreeNode* factor() {
        if (peek().type == IDENTIFIER && !isDeclared(peek().text))
            report(peek(), "is not declared");
        if (peek().type == NUMBER || peek().type == IDENTIFIER)
            return new TreeNode(take().text);
        if (peek().text == "(") {
            take();
            if (++depth > 100) {
                fail("less nesting");
                depth--;
                return new TreeNode("Error");
            }
            TreeNode* inside = expression();
            if (error.empty()) expect(")");
            depth--;
            return inside;
        }
        fail("a number, variable or '('");
        return new TreeNode("Error");
    }

public:
    int errorLine = 0;
    std::vector<Symbol> symbols;

    Parser(const std::vector<Token>& list) {
        for (const Token& t : list) tokens.enqueue(t);
    }

    // Caller must delete the returned tree.
    TreeNode* parse() {
        TreeNode* root = new TreeNode("Program");
        while (error.empty() && peek().type != END_OF_FILE) root->add(statement());
        return root;
    }

    bool hasError() const { return !error.empty(); }
    std::string getError() const { return error; }
};

#endif
