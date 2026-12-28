# Mini Compiler Front-End (Lexer and Syntax Checker)

A C++ console program that tokenizes a small language, checks its syntax, shows the parse tree, produces three-address code and runs it.

## Data structures
- **Queue:** holds tokens; the parser reads them from the front.
- **Stack:** checks that brackets are balanced.
- **Parse tree:** built while parsing.
- **Symbol table:** finds undeclared and twice declared variables.

## The language
    int x = 5;
    x = x + 1;
    print x * 2;
    if (x > 3) { print x; } else { print 0; }
    while (x < 10) { x = x + 1; }
    if (x > 0 && !(x == 3)) { print -x % 2; } else if (x == 0) { print 0; }

Operators: `+ - * / %`, comparisons, `&& || !` and unary minus. Each block has its own scope; a shadowed variable is shown as `x#2`.

Comments start with `//`.

## Files
| File | Contents |
|---|---|
| `main.cpp` | Menu, output and bracket check |
| `Lexer.h` | Breaks code into tokens |
| `Parser.h` | Grammar rules and parse tree |
| `CodeGen.h` | Three-address code from the tree |
| `Interpreter.h` | Runs the three-address code |
| `DataStructures.h` | Stack and Queue |
| `samples/` | Example programs |

## Build and run
    g++ main.cpp -o main
    ./main

On Windows use `.\main`. To load a sample, choose 2 and enter `samples/correct.txt`.

## Limitations
The only type is `int`. `&&` and `||` short-circuit. A run stops after 100000 steps or 200 printed lines. Lexical and bracket errors are reported before parsing starts.

## Tests
    bash tests/run.sh
