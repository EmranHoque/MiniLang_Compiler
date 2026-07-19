# MiniLang Compiler

A complete, multi-phase compiler for **MiniLang** — a small, statically-typed, C-like programming language — implemented in C using Flex and Bison.

Built as the final project for **CSE-712: Compiler Lab**, University of Chittagong.

---

## Features

The compiler implements every classical stage of the compilation pipeline:

| Phase | Tool / Module | Output |
|---|---|---|
| Lexical Analysis | Flex (`lexer.l`) | Token stream |
| Syntax Analysis | Bison (`parser.y`) | Abstract Syntax Tree |
| Semantic Analysis | `semantic.c` | Typed & annotated AST |
| TAC Generation | `codegen.c` | Three-Address Code |
| Optimisation | `codegen.c` | Optimised TAC |
| Target Code Generation | `codegen.c` | Stack-machine pseudo-assembly |

### MiniLang Language Support

- Variable declarations: `int` and `bool` types
- Arithmetic operators: `+`, `-`, `*`, `/`
- Relational operators: `<`, `>`, `==`, `!=`
- Logical operators: `&&`, `||`, `!`
- Control flow: `if`, `if-else`, `while`
- Block scoping with `{ }`
- `print()` statement
- Boolean literals: `true`, `false`
- Single-line (`//`) and multi-line (`/* */`) comments

### Optimisation Passes

Applied in order, repeated for up to 4 fixed-point iterations:

1. **Constant folding** — evaluates `6 * 7` → `42` at compile time
2. **Algebraic simplification** — eliminates `x * 1`, `x + 0`, etc.
3. **Copy propagation** — replaces unnecessary temporaries
4. **Dead temporary elimination** — removes temporaries that are never read
5. **Unreachable code elimination** — removes code after unconditional jumps

---

## Project Structure

```
MiniCompiler/
├── lexer.l               # Flex lexer
├── parser.y              # Bison parser + AST construction
├── ast.c / ast.h         # AST node definitions and constructors
├── symbol_table.c / .h   # Scoped hash-table symbol table
├── semantic.c / .h       # Type checker and scope analyser
├── codegen.c / .h        # TAC generation, optimisation, target codegen
├── main.c                # Entry point
├── Makefile
├── test1_basic.ml
├── test2_control.ml
├── test3_scope.ml
├── test4_errors.ml
└── test5_complex.ml
```

---

## Building

**Dependencies:** `gcc`, `flex`, `bison`

```bash
# Build using the Makefile (recommended)
make

# Or manually
flex lexer.l
bison -d parser.y
gcc lex.yy.c parser.tab.c ast.c symbol_table.c semantic.c codegen.c main.c -o minicompiler
```

---

## Usage

```bash
./minicompiler <source_file.ml>
```

The compiler writes its output to `output.tac`, which contains:

1. The unoptimised Three-Address Code
2. The optimised Three-Address Code
3. The target stack-machine pseudo-assembly

### Example

```bash
./minicompiler testcases/test5_complex.ml
cat output.tac
```

**Input (`test5_complex.ml`):**
```c
int n = 5;
int c = 6 * 7;
print(c);        // 42

int a = n * 1;
print(a);        // 5
```

**Optimised TAC output:**
```
c_0 = 42
print c_0
a_1 = n_2
print a_1
```

---

## Error Handling

The compiler reports errors with line numbers across all three phases:

```
Lexical Error  (line N): unexpected character '$'
Syntax Error   (line N): syntax error
Semantic Error (line N): type mismatch: cannot assign int to 'flag' (bool)
```

Semantic analysis accumulates all errors before aborting, so multiple issues are reported in a single pass.

---

## Test Cases

| File | Tests |
|---|---|
| `test1_basic.ml` | Declarations, arithmetic, constant folding |
| `test2_control.ml` | `while` loops, `if-else`, boolean expressions |
| `test3_scope.ml` | Nested scopes, variable shadowing |
| `test4_errors.ml` | Semantic error detection (undeclared vars, type mismatches) |
| `test5_complex.ml` | Nested loops, multiple optimisation passes |

Run all tests:
```bash
make test
```

---

## Acknowledgements

| Roll ID | Name |
|---|---|
| 22701019 | Ahamad Abdullah Tanjim |
| 22701038 | Md. Emranul Hoque |
| 22701044 | Tusher Shubhro Chakma Aadar |
| 22701074 | Abu Ruhan Mahamud |

**Course:** CSE-712 Compiler Lab, University of Chittagong  
**Supervisor:** Samia Muntaha, Lecturer, Dept. of Computer Science and Engineering
