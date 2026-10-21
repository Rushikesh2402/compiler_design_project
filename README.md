[README.md](https://github.com/user-attachments/files/33780398/README.md)
# Compiler Error Analysis and Code Optimization

## Project Overview

This project is a simple compiler-design implementation that demonstrates lexical analysis, syntax analysis, semantic checking, intermediate code generation, and basic code optimization.

## Source Files

- `compiler.h` — Shared data structures, constants, and function declarations.
- `lexer.l` — Flex rules for recognizing tokens and reporting lexical errors.
- `parser.y` — Bison grammar rules for parsing statements and expressions and invoking semantic checks.
- `main.c` — Symbol-table handling, semantic validation, intermediate-code generation, optimization, and output.
- `input.mc` — Sample source program used to test the compiler.

## Requirements

- GCC
- Flex
- Bison
- A compatible terminal environment, such as MSYS2 UCRT64 on Windows

## Build Instructions

Run these commands from the project directory in an environment with Flex, Bison, and GCC installed:

```bash
bison -d parser.y
flex lexer.l
gcc -o compiler.exe main.c parser.tab.c lex.yy.c
```

If your project uses different build commands or filenames, use the commands that have been tested successfully with your current source files.

## Run

Run the compiled program using the input file as appropriate for the command-line interface implemented in `main.c`. For example, if the program reads from standard input:

```bash
./compiler.exe < input.mc
```

## Features

- Token recognition using Flex.
- Grammar-based syntax analysis using Bison.
- Symbol-table-based checks for declarations and assignments.
- Reporting of lexical, syntax, and semantic errors.
- Intermediate-code generation.
- Basic code optimization.

The exact supported language constructs and optimization rules are limited to those implemented in the current source code.

## Project Report

See the accompanying project report for the project explanation, sample outputs, and assessment screenshots.
