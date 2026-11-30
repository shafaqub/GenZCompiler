# AERIS – GenZ Compiler

AERIS is a custom compiler developed in **C++** to demonstrate the fundamental phases of compiler construction. It uses a custom programming language with its own keywords, data types, operators, and syntax.

The compiler processes source code through lexical analysis, syntax analysis, Abstract Syntax Tree (AST) generation, and semantic analysis. It also provides error detection and reporting throughout the compilation process.

## Features

### 1. Lexical Analysis

The lexical analyzer reads the source program and converts it into a sequence of tokens.

Implemented features include:

- Keyword recognition
- Identifier recognition
- Whole number and other supported literal recognition
- Arithmetic operator recognition
- Relational and equality operator recognition
- Assignment and initialization operator recognition
- Logical operator recognition
- Delimiter and punctuation recognition
- End-of-file token recognition
- Token stream generation
- Symbol table generation

### 2. Syntax Analysis

The parser checks whether the sequence of tokens follows the grammar rules of the AERIS language.

Implemented features include:

- Syntax validation
- Declaration parsing
- Expression parsing
- Operator precedence handling
- Unary operator parsing
- Logical and relational expression parsing
- Function and statement parsing
- Main block validation
- Syntax error detection and recovery

### 3. Abstract Syntax Tree (AST)

After successful syntax analysis, the compiler constructs an Abstract Syntax Tree representing the structure of the source program.

The AST is used by the semantic analyzer for further program validation.

The compiler currently displays an AST summary containing:

- Program name
- Number of global declarations
- Number of functions
- Main block availability

### 4. Semantic Analysis

The semantic analyzer checks the meaning and consistency of the program after successful parsing.

Its responsibilities include:

- Symbol and declaration checking
- Scope validation
- Data type checking
- Expression type validation
- Assignment compatibility checking
- Function-related semantic validation

### 5. Error Handling

A shared error-handling mechanism collects and reports compiler errors.

The compiler supports diagnostics from different compilation phases:

- Lexical errors
- Syntax errors
- Semantic errors

Error reports include diagnostic information such as error codes, messages, and source locations where available.

The compiler also controls the compilation pipeline:

- Semantic analysis is skipped if lexical analysis fails.
- Semantic analysis is skipped if syntax analysis fails.
- Semantic analysis runs after successful syntax analysis.

## Compiler Workflow

```text
             Source Code
                  |
                  v
          Lexical Analysis
                  |
                  v
          Token Generation
                  |
                  v
          Syntax Analysis
                  |
                  v
        AST Construction
                  |
                  v
         Semantic Analysis
                  |
                  v
        Compilation Result
```

If an earlier compilation phase reports errors, the compiler stops before proceeding to the dependent phase.

## Project Structure

```text
AERIS/
│
├── src/
│   ├── lexer/
│   │   ├── lexer.cpp
│   │   ├── lexer.h
│   │   └── lexer_runner.cpp
│   │
│   ├── Parser/
│   │   ├── parser.cpp
│   │   └── parser.h
│   │
│   ├── Semantic/
│   │   ├── Semantic.cpp
│   │   └── Semantic.h
│   │
│   ├── ast/
│   │   └── ast.h
│   │
│   ├── errors/
│   │   ├── error_handler.cpp
│   │   └── error_handler.h
│   │
│   ├── output/
│   │   ├── tokens.txt
│   │   ├── symbol_table.txt
│   │   ├── lexical_errors.txt
│   │   └── compiler_errors.txt
│   │
│   └── main.cpp
│
├── input_code.txt
├── aeris.exe
└── README.md
```

*Note: The structure above represents the main compiler components. Additional files may exist in the project.*

## Technologies Used

- **Programming Language:** C++
- **Compiler Standard:** C++11
- **Compiler:** GCC / G++
- **Development Environment:** Visual Studio Code / Windows
- **Version Control:** Git and GitHub

## Build Instructions

Open PowerShell in the project root directory.

Compile the project using:

```powershell
$files = Get-ChildItem .\src -Recurse -Filter *.cpp |
    Where-Object { $_.Name -ne "symbol_table.cpp" } |
    ForEach-Object { $_.FullName }

g++ -std=c++11 -Wall -Wextra -I.\src $files -o aeris.exe
```

The duplicate `symbol_table.cpp` implementation is excluded from this build command.

## Running the Compiler

Run the executable:

```powershell
.\aeris.exe
```

The compiler reads the source program from:

```text
input_code.txt
```

Modify this file to test different programs and compiler features.

## Output Files

The compiler generates output files inside `src/output/`.

| File | Description |
|---|---|
| `tokens.txt` | Generated token stream |
| `symbol_table.txt` | Symbol table information |
| `lexical_errors.txt` | Lexical error information |
| `compiler_errors.txt` | Compiler error information |

The compiler also displays compilation progress, AST summary information, and the final compilation result in the terminal.

## Testing

The compiler is tested using different source programs to verify its individual phases and overall compilation workflow.

Testing categories include:

- Valid and invalid lexical inputs
- Valid and invalid syntax
- Expression precedence and associativity
- Semantic type checking
- Declaration and scope validation
- Error detection and recovery
- Compilation pipeline behavior

Test results and screenshots are documented separately.

## Development Status

The following compiler components have been implemented:

- [x] Lexical Analysis
- [x] Token Generation
- [x] Symbol Table Generation
- [x] Lexical Error Handling
- [x] Syntax Analysis
- [x] AST Construction
- [x] Semantic Analysis
- [x] Compiler Error Handling
- [x] Compilation Pipeline Integration

## Project Scope

AERIS focuses on the fundamental phases of compiler construction, from source-code analysis to semantic validation.

The current project scope does not include machine-code generation, assembly generation, or optimization.

---

**AERIS – GenZ Compiler**  
*A custom compiler built using C++.*