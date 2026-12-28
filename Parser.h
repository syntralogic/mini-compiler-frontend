// Parser: checks the grammar and variables, and builds a parse tree.
#ifndef PARSER_H
#define PARSER_H

#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "DataStructures.h"
#include "Lexer.h"

struct TreeNode {
    std::string label;
    std::vector<TreeNode*> children;

    int line = 0;

    TreeNode(const std::string& text, int sourceLine = 0) : label(text), line(sourceLine) {}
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
    int line;             // where it was declared
    int scope;            // 0 = global, 1 = inside one block, ...
    std::string unique;   // name used in the tree (x, x#2, ...)
    bool visible;         // false after its block ends
    bool initialized;     // true once it surely has a value
};

struct Message {
    int line;
    int column;
    std::string text;
};

/* Grammar
   program    -> statement*
   statement  -> "int" ID ["=" expr] ";" | ID "=" expr ";" | "print" expr ";"
               | "if" "(" expr ")" block ["else" (block | if-statement)]
               | "while" "(" expr ")" block
   block      -> "{" statement* "}"
   expr       -> and  { "||" and }
   and        -> comparison { "&&" comparison }
   comparison -> sum [ (== != < > <= >=) sum ]
   sum        -> term  { (+ -) term }
   term       -> unary { (* / %) unary }
   unary      -> ("-" | "!") unary | factor
   factor     -> NUMBER | ID | "(" expr ")"
*/
class Parser {
    static const int MAX_DEPTH = 100;        // nesting limit (protects the call stack)
    static const int MAX_OPERATORS = 2000;   // tree size limit
    static const size_t MAX_ERRORS = 20;

    Queue<Token> tokens;
    bool panic = false;   // true after a syntax error, until we recover
    int depth = 0;
    int operators = 0;
    int scope = 0;

    Token peek() const { return tokens.front(); }

    Token take() {
        Token t = tokens.front();
        if (t.type != END_OF_FILE) tokens.dequeue();   // the end token stays
        return t;
    }

    bool stopped() const { return errors.size() >= MAX_ERRORS; }

    void addError(const Token& t, const std::string& text) {
        if (!stopped()) errors.push_back({t.line, t.column, text});
    }

    // Syntax error: only the first one until we recover.
    void fail(const std::string& expected) {
        if (panic) return;
        panic = true;
        addError(peek(), "Expected " + expected + " but found '" + peek().text + "'");
    }

    void expect(const std::string& text) {
        if (panic) return;
        if (peek().text == text) take();
        else fail("'" + text + "'");
    }

    // Skips the broken statement so that later errors can also be found.
    void recover() {
        int open = 0;
        while (peek().type != END_OF_FILE) {
            std::string s = peek().text;
            if (open == 0 && (s == "int" || s == "print" || s == "if" || s == "while" || s == "}")) break;
            take();
            if (s == "{") open++;
            else if (s == "}") open--;
            if (open == 0 && (s == ";" || (s == "}" && peek().text != "else"))) break;
        }
        panic = false;
    }

    // Innermost visible variable with this name, or -1.
    int find(const std::string& name) const {
        for (int i = (int)symbols.size() - 1; i >= 0; i--)
            if (symbols[i].visible && symbols[i].name == name) return i;
        return -1;
    }

    // Adds the variable and puts its name in front of the declaration node.
    void declare(const Token& t, bool initialized, TreeNode* node) {
        std::string unique = t.text;
        int old = find(t.text);
        if (old >= 0 && symbols[old].scope == scope) {
            addError(t, "Variable '" + t.text + "' is declared twice");
        } else {
            int count = 1;
            for (const Symbol& s : symbols)
                if (s.name == t.text) count++;
            if (count > 1) {
                std::ostringstream out;
                out << t.text << '#' << count;
                unique = out.str();
            }
            symbols.push_back({t.text, t.line, scope, unique, true, initialized});
        }
        node->children.insert(node->children.begin(), new TreeNode(unique));
    }

    // A variable read inside an expression.
    TreeNode* use(const Token& t) {
        int i = find(t.text);
        if (i < 0) {
            addError(t, "Variable '" + t.text + "' is not declared");
            return new TreeNode(t.text);
        }
        if (!symbols[i].initialized)
            warnings.push_back({t.line, t.column, "Variable '" + t.text + "' may be used before it gets a value"});
        return new TreeNode(symbols[i].unique);
    }

    std::vector<bool> saveState() const {
        std::vector<bool> state;
        for (const Symbol& s : symbols) state.push_back(s.initialized);
        return state;
    }

    void restoreState(const std::vector<bool>& state) {
        for (size_t i = 0; i < state.size(); i++) symbols[i].initialized = state[i];
    }

    TreeNode* statement() {
        Token t = peek();
        if (t.text == "int") {
            take();
            TreeNode* node = new TreeNode("Declaration", t.line);
            if (peek().type != IDENTIFIER) {
                fail("a variable name");
                return node;
            }
            Token name = take();
            bool hasValue = peek().text == "=";
            if (hasValue) {
                take();
                node->add(expression());
            }
            // Declared even if ';' is missing, to avoid false "not declared" errors.
            declare(name, hasValue, node);
            expect(";");
            return node;
        }
        if (t.type == IDENTIFIER) {
            take();
            TreeNode* node = new TreeNode("Assignment", t.line);
            int i = find(t.text);
            if (i < 0) addError(t, "Variable '" + t.text + "' is not declared");
            node->add(new TreeNode(i < 0 ? t.text : symbols[i].unique));
            expect("=");
            if (!panic) {
                node->add(expression());
                if (i >= 0) symbols[i].initialized = true;
            }
            expect(";");
            return node;
        }
        if (t.text == "print") {
            take();
            TreeNode* node = new TreeNode("Print", t.line);
            node->add(expression());
            expect(";");
            return node;
        }
        if (t.text == "if") return ifStatement();
        if (t.text == "while") {
            take();
            TreeNode* node = new TreeNode("While", t.line);
            expect("(");
            if (!panic) node->add(expression());
            expect(")");
            std::vector<bool> before = saveState();
            if (!panic) node->add(block());
            restoreState(before);   // the loop may run zero times
            return node;
        }
        fail("a statement");
        return new TreeNode("Error");
    }

    TreeNode* ifStatement() {
        TreeNode* node = new TreeNode("If", take().line);
        expect("(");
        if (!panic) node->add(expression());
        expect(")");
        std::vector<bool> before = saveState();
        if (!panic) node->add(block());
        std::vector<bool> afterThen = saveState();
        restoreState(before);
        if (!panic && peek().text == "else") {
            take();
            TreeNode* other = node->add(new TreeNode("Else"));
            if (peek().text == "if") {
                if (++depth > MAX_DEPTH) fail("less nesting");
                else other->add(ifStatement());
                depth--;
            } else {
                other->add(block());
            }
            // Initialized after if/else only when both branches set it.
            for (size_t i = 0; i < before.size(); i++)
                symbols[i].initialized = before[i] || (afterThen[i] && symbols[i].initialized);
        }
        return node;
    }

    TreeNode* block() {
        TreeNode* node = new TreeNode("Block");
        if (++depth > MAX_DEPTH) fail("less nesting");
        expect("{");
        if (!panic) {
            scope++;
            while (!stopped() && peek().text != "}" && peek().type != END_OF_FILE) {
                node->add(statement());
                if (panic) recover();
            }
            for (Symbol& s : symbols)
                if (s.scope == scope) s.visible = false;
            scope--;
            expect("}");
        }
        depth--;
        return node;
    }

    bool allowOperator() {
        if (++operators <= MAX_OPERATORS) return true;
        fail("fewer operators");
        return false;
    }

    TreeNode* join(const std::string& op, TreeNode* left, TreeNode* right, int line) {
        TreeNode* node = new TreeNode(op, line);
        node->add(left);
        node->add(right);
        return node;
    }

    TreeNode* expression() {
        TreeNode* left = andExpression();
        while (!panic && peek().text == "||" && allowOperator()) {
            Token sign = take();
            TreeNode* right = andExpression();
            left = join(sign.text, left, right, sign.line);
        }
        return left;
    }

    TreeNode* andExpression() {
        TreeNode* left = comparison();
        while (!panic && peek().text == "&&" && allowOperator()) {
            Token sign = take();
            TreeNode* right = comparison();
            left = join(sign.text, left, right, sign.line);
        }
        return left;
    }

    TreeNode* comparison() {
        TreeNode* left = sum();
        std::string op = peek().text;
        if (!panic && (op == "==" || op == "!=" || op == "<" || op == ">" || op == "<=" || op == ">=")
            && allowOperator()) {
            int line = take().line;
            TreeNode* right = sum();
            return join(op, left, right, line);
        }
        return left;
    }

    TreeNode* sum() {
        TreeNode* left = term();
        while (!panic && (peek().text == "+" || peek().text == "-") && allowOperator()) {
            Token sign = take();
            TreeNode* right = term();
            left = join(sign.text, left, right, sign.line);
        }
        return left;
    }

    TreeNode* term() {
        TreeNode* left = unary();
        while (!panic && (peek().text == "*" || peek().text == "/" || peek().text == "%") && allowOperator()) {
            Token sign = take();
            std::string op = sign.text;
            Token divisor = peek();
            TreeNode* right = unary();
            if (op != "*" && right->label.find_first_not_of('0') == std::string::npos)
                addError(divisor, "Division by zero");
            left = join(op, left, right, sign.line);
        }
        return left;
    }

    TreeNode* unary() {
        if (peek().text != "-" && peek().text != "!") return factor();
        if (++depth > MAX_DEPTH) {
            fail("less nesting");
            depth--;
            return new TreeNode("Error");
        }
        Token sign = take();
        TreeNode* node = new TreeNode(sign.text, sign.line);
        node->add(unary());
        depth--;
        return node;
    }

    TreeNode* factor() {
        if (peek().type == NUMBER) {
            Token t = take();
            size_t first = t.text.find_first_not_of('0');
            std::string digits = first == std::string::npos ? "0" : t.text.substr(first);
            if (digits.size() > 10 || (digits.size() == 10 && digits > "2147483647"))
                addError(t, "Number '" + t.text + "' is too large for int");
            return new TreeNode(t.text);
        }
        if (peek().type == IDENTIFIER) return use(take());
        if (peek().text == "(") {
            take();
            if (++depth > MAX_DEPTH) {
                fail("less nesting");
                depth--;
                return new TreeNode("Error");
            }
            TreeNode* inside = expression();
            expect(")");
            depth--;
            return inside;
        }
        fail("a number, variable or '('");
        return new TreeNode("Error");
    }

public:
    std::vector<Symbol> symbols;
    std::vector<Message> errors;
    std::vector<Message> warnings;

    Parser(const std::vector<Token>& list) {
        for (const Token& t : list) tokens.enqueue(t);
    }

    // Caller must delete the returned tree.
    TreeNode* parse() {
        TreeNode* root = new TreeNode("Program");
        while (!stopped() && peek().type != END_OF_FILE) {
            if (peek().text == "}") {
                fail("a statement");
                take();
                panic = false;
                continue;
            }
            root->add(statement());
            if (panic) recover();
        }
        return root;
    }

    bool hasError() const { return !errors.empty(); }
};

#endif
