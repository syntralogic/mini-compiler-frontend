#!/usr/bin/env bash
# Builds the compiler and checks its output for small programs.
cd "$(dirname "$0")/.." || exit 1
bin=$(mktemp)
g++ -std=c++11 -Wall -Wextra main.cpp -o "$bin" || exit 1
failed=0
check() {   # code, text that must appear
    out=$(printf '1\n%b\nEND\n5\n' "$1" | "$bin")
    if grep -qF -- "$2" <<< "$out"; then echo "ok   $1"; else echo "FAIL $1 (wanted: $2)"; failed=1; fi
}
valid="Code is valid"
check 'int x = -5; print -x % 2;' "$valid"
check 'int x = 1; if (x > 0 && !(x == 2) || x < 0) { print x; }' "$valid"
check 'int x = 1; if (x == 0) { print 0; } else if (x == 1) { print 1; } else { print 2; }' "$valid"
check 'int x = 1; if (x) { int x = 2; print x; }' 'x#2 = 2'
check 'int x = 1; if (x) { int y = 2; } print y;' "'y' is not declared"
check 'int x; print x;' 'used before it gets a value'
check 'int x; if (1) { x = 1; } else { x = 2; } print x;' "$valid"
check 'int a = 10\nprint b;' "'b' is not declared"
check 'int a = 10\nprint a;' "Expected ';'"
check 'print ;\nprint z;' "'z' is not declared"
check 'if (1 { print 1; }' 'is never closed'
check 'int x = 2147483647;' "$valid"
check 'int x = 2147483648;' 'too large'
check 'print 1 / 0;' 'Division by zero'
check 'print 1 & 2;' 'invalid token'
check 'else { print 1; } print q;' "'q' is not declared"
check 'if (1) { int = 3; print 1 } print w;' "'w' is not declared"
check 'int i = 0; int s = 0; while (i < 5) { i = i + 1; s = s + i; } print s * 100;' '1500'
check 'int x = 0; if (x != 0 && 10 / x > 1) { print 1; } else { print 777; }' '777'
check 'int x = 0; if (x == 0 || 10 / x > 1) { print 888; }' '888'
check 'int t1 = 5; print 2 * 3 + t1;' '11'
check 'int x = 0; print 1 / x;' 'Runtime error, line 1: Division by zero'
check 'while (1) { }' 'endless loop'
check 'int x = 2147483647; print x + 1;' 'Integer overflow'
check 'int x; print x;' 'has no value'
check 'int a = 1;\nprint zz;' 'Line 2, column 7'
rm -f "$bin"
exit $failed
