# PL-0-Compiler
A recursive descent parser and code generator for the extended PL/0 language

This project is a compiler for the extended PL/0 programming language, implemented in C.
It uses a Recursive Descent Parser for syntactic analysis and a Code Generator that produces assembly-like instructions for execution on a virtual machine.

The compiler follows the traditional phases of compilation:
1. Lexical Analysis – Tokenizes the input source code.
2. Parsing (Recursive Descent) – Ensures syntactic correctness using a hand-written parser.
3. Semantic Analysis – Performs symbol table management and scope checking.
4. Code Generation – Produces instructions for the PL/0 stack-based virtual machine.
5. Execution – Code can be run on the included PL/0 Virtual Machine.
