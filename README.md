# Mini Compiler Front-End (Lexer and Syntax Checker)

A C++ console program that tokenizes a small language, checks its syntax, shows the parse tree and produces three-address code.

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

Comments start with `//`.

## Files
| File | Contents |
|---|---|
| `main.cpp` | Menu, output and bracket check |
| `Lexer.h` | Breaks code into tokens |
| `Parser.h` | Grammar rules and parse tree |
| `CodeGen.h` | Three-address code from the tree |
| `DataStructures.h` | Stack and Queue |
| `samples/` | Example programs |

## Build and run
    g++ main.cpp -o main
    ./main

On Windows use `.\main`. To load a sample, choose 2 and enter `samples/correct.txt`.

## Limitations
This is only a front-end: it does not run the code. There is one scope for all variables. Parsing stops at the first error.
