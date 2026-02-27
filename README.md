# qb

qb is a small programming language I built in C++20 to understand how interpreters actually work.

It started as a simple expression evaluator and gradually grew into a language with functions, closures, arrays, and a proper static resolution phase.

---

## What qb Looks Like

### Variables:

```qb
let x = 10;
print x;
```

### Conditionals and loops:

```let n = 3;

while (n > 0) {
    print n;
    n = n - 1;
}
```

### Functions:

```
fun add(a, b) {
    return a + b;
}
print add(3, 4);

```

### Recursion:

```
fun fact(n) {
    if (n == 0) return 1;
    return n * fact(n - 1);
}
print fact(5);
```

### Closures (lexical scoping):

```
fun outer() {
    let x = 42;

    fun inner() {
        return x;
    }

    return inner;
}

let f = outer();
print f();
```

### Arrays:

```
let a = [1, 2, 3];
a[1] = 42;

print a;
print a[0];
```

### Arrays are reference types:

```
let a = [1, 2];
let b = a;

b[0] = 99;

print a;   // [99, 2]

```

## Architecture

Source
→ Lexer
→ Recursive descent parser
→ AST
→ Resolver
→ Tree walking interpreter

Key Design Choices

Functions capture their defining environment i.e Lexical Scoping.

Arrays and functions are heap-allocated and shared via std::shared_ptr.

Return statements use exception-based unwinding.

The resolver phase performs static checks before interpretation.

### Build

```
g++ -std=c++20 -Wall -Wextra -pedantic src/*.cpp -o qb
```

### Run

```
./qb program.qb
```

### Example:

```
./qb examples/recursion.qb
```
