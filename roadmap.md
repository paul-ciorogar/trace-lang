# Suru Language Compiler Roadmap

## Phase 1: Foundation (v0.1.0 - v0.3.0)
**Goal**: Core language features working end-to-end

### v0.1.0 - Minimal Viable Compiler
- **Lexer**: Tokenize basic syntax
  - Identifiers, keywords, operators
  - Numbers (decimal, binary `0b`, octal `0o`, hex `0x`)
  - Strings (double quotes, basic backtick interpolation)
  - Booleans (`true`, `false`)
- **Parser**: Build parse tree for basic constructs
  - Main function definition
  - Print function call
- **Tooling**:
  - Format tool for code formatting
- **AST Interpreter**: Build AST from parse tree. Execute AST directly
- **Standard Library Basics**: Print function
- **Milestone**: Run "Hello World" and basic logical expressions

### v0.2.0 - Pattern Matching & Control Flow
- **Pattern Matching**: `match` expressions
  - Variable declarations (`name: value`)
  - Simple expressions (logical)
  - Value matching
  - Default case (`_`)
- **Milestone**: Run programs using pattern matching for control flow

### v0.3.0 - Functions & Lexical Scoping
- **Function Definitions**: 
  - Without type annotations
  - Generic functions (simple cases)
- **Function Calls**: Positional arguments
- **Lexical Scoping**: Strict function-level scoping
- **Access Rules**: Parameters, local vars, global constants only
- **Milestone**: Run programs with multiple functions and proper scoping

## Phase 2: Language Server Protocol (LSP) Foundation (v0.4.0 - v0.6.0)
**Goal**: Establish LSP infrastructure to enable interactive development and IDE support

### v0.4.0 - LSP Server Foundation & Syntax Highlighting
- **LSP Server Architecture**:
  - JSON-RPC communication protocol implementation
  - Message parsing and response handling
  - Server initialization and capability negotiation
- **Syntax Highlighting**:
  - TextMate grammar for Suru syntax
  - Token classification (keywords, identifiers, strings, numbers, operators)
  - Support for string interpolation highlighting
- **Document Management**:
  - Track open documents and changes
  - Incremental document sync
  - Version tracking
- **Basic Server Lifecycle**: Initialize, shutdown, exit
- **Milestone**: Suru files display with proper syntax highlighting in LSP-compatible editors

### v0.5.0 - Diagnostics & Error Reporting
- **Real-time Diagnostics**:
  - Lexer error reporting (invalid tokens, malformed strings)
  - Parser error reporting (syntax errors, unexpected tokens)
  - Error location tracking (line, column, range)
- **Diagnostic Publishing**:
  - Push diagnostics to client on file change
  - Error severity levels (error, warning, info, hint)
  - Diagnostic messages with helpful context
- **Multi-file Support**:
  - Track multiple open documents
  - Per-document diagnostic caching
- **Performance Optimization**:
  - Debouncing for frequent edits
  - Background parsing
- **Milestone**: Developers see syntax and parse errors in real-time as they type

### v0.6.0 - Code Completion & Hover Information
- **Symbol Table Integration**:
  - Track function definitions and variables
  - Scope-aware symbol lookup
  - Build symbol index from parsed AST
- **Code Completion**:
  - Complete function names
  - Complete variable names in scope
  - Complete keywords (match, return, true, false)
- **Milestone**: Interactive development with autocomplete and inline information

## Phase 3: LLVM Code Generation (v0.7.0)
**Goal**: Replace interpreter with LLVM-based native code generation

### v0.7.0 - LLVM Compiler Backend
- **Docker Setup**: Dockerfile with LLVM 18+ and build dependencies
- **LLVM Infrastructure**: Initialize LLVM Context, Module, IR Builder
- **Basic Code Generation**:
  - Variables (alloca/load/store)
  - String and boolean literals
  - Expression compilation (boolean operators)
- **Control Flow**: Match expressions and statements with LLVM branches
- **Function Support**:
  - Function declarations and calls
  - Parameters and return statements
  - Nested functions
- **Runtime & Linking**:
  - Print function (printf wrapper)
  - Binary generation and linking
- **Testing**: Port all integration tests to LLVM backend
- **Milestone**: Full feature parity with current interpreter (v0.1.0-v0.3.0), native executable generation

---

## Phase 4: Type System & Core Features (v0.8.0 - v0.11.0)
**Goal**: Implement Suru's unique type system and structural typing

### v0.8.0 - Structural Type System
- **Type Definitions**: 
  - Simple types (flags like `type Success`)
  - Type aliases (`type UserId: Number`)
  - Alternative types (`type Status: Success, Error, Loading`)
  - Record types with fields and methods
- **Structural Typing**: Type compatibility by shape, not name (hindley Miller)
- **Type Checking**: Structural equivalence checking
- **Better Error Messages**: Type mismatch explanations
- **Method Calls**: Dot notation for methods
- **Built-in Methods**: Basic string and number methods
- **LSP updates**: Context-aware suggestions 
- **LSP Hover Information**:
  - Show function signatures on hover
  - Display variable types 
  - Show documentation comments (when available)
- **LSP Signature Help**:
  - Parameter hints for function calls
  - Highlight current parameter
- **Milestone**: Run programs using structural typing with multiple record types

### v0.9.0 - Advanced Types & Composition
- **Type Composition**: Using `+` operator
  - Struct composition
  - Type extension
  - Method composition with `+` prefix
- **Generic Types**: 
  - Single type parameters (`List<T>`)
  - Multiple type parameters (`Map<K, V>`)
  - Basic constraints
- **Union Types**: Multi-variant types
- **Milestone**: Run programs with generic collections and type composition working

### v0.10.0 - Collections & Iteration
- **Collection Types**: `List<T>`, `Set<T>`, `Map<K,V>`
- **Unified Syntax**: `[]` for all collections, type-driven interpretation
- **Collection Methods**: 
  - `.each()`, `.map()`, `.filter()`
  - Iteration with continuation types
- **Number Iteration**: `.times()` method
- **Continuation Types**: `Continue`, `Break<T>`, `Produce<T>`
- **Milestone**: Run programs with complex data processing with collections

### v0.11.0 - Privacy & Encapsulation
- **Private Members**: `_` prefix for private fields and methods
- **Public Interface**: Type declarations define public API
- **Constructor Functions**: Type-named constructors
- **Instance Methods**: Per-instance implementations
- **`this` Reference**: Self-reference in methods
- **Milestone**: Properly encapsulated types with clean public/private separation

## Phase 5: Advanced Language Features (v0.12.0 - v0.14.0)
**Goal**: Currying, pipelines, and error handling

### v0.12.0 - Currying & Partial Application
- **Placeholder Currying**: Using `_` for partial application
- **Explicit Partial**: `partial` keyword for many-argument functions
- **Method Currying**: Currying on type methods
- **Function Composition**: Curried functions in pipelines
- **Milestone**: Complex functional programming patterns working

### v0.13.0 - Pipeline Operator & Error Handling
- **Pipeline Operator**: `|` for chaining operations
- **Result Types**: `Result<T, E>`, `Option<T>`, `Response<T, E>`, `Either<L, R>`
- **Try Operator**: `try` keyword for error short-circuiting
- **Try Compatibility**: Works with any 2-variant union type
- **Pipeline + Try**: Combining operators for clean error handling
- **Milestone**: Complex data pipelines with proper error propagation

### v0.14.0 - Modules & Organization
- **Module System**: 
  - Module declarations
  - Import statements (aliased, selective, wildcard)
  - Export declarations
- **File Structure**: `.suru` files, module directories
- **Module Resolution**: Finding and loading modules
- **Main Function**: Entry point in main module
- **Milestone**: Multi-file projects with proper module structure

## Phase 6: Polish & Advanced Features (v0.15.0 - v0.17.0)
**Goal**: String interpolation, overloading, and documentation

### v0.15.0 - String Interpolation
- **Basic Interpolation**: Single backtick with `{expr}`
- **Multi-line Strings**: Backtick followed by newline
- **Nested Interpolation**: Multiple backtick levels
  - `{{}}` for double backticks
  - `{{{}}}` for triple backticks
  - `{{{{}}}}` for quadruple backticks
- **Escape Sequences**: `\n`, `\t`, `\xNN`, `\uNNNN`, `\UNNNNNNNN`
- **Milestone**: Complex string templating and formatting

### v0.16.0 - Function & Method Overloading
- **Function Overloading**: Same name, different parameter types
- **Return Type Overloading**: Same signature, different return types
- **Method Overloading**: Overloaded methods in types
- **Overload Resolution**: Choose correct overload at compile time
- **Milestone**: Type-safe overloading across the language

### v0.17.0 - Documentation System
- **Doc Comments**: Markdown between `====` delimiters
- **Doc Annotations**: 
  - `@param`, `@return`, `@example`
  - `@deprecated`, `@experimental`, `@todo`
  - `@see`, `@link`, `@author`, `@since`
- **Doc Generation**: Extract documentation to readable format
- **Milestone**: Syntax is final

## Phase 7: Advanced LSP Features (v0.18.0)
**Goal**: Add mocking and simulation using LSP commands

### v0.18.0 - LSP Commands & Interactive Development
- **Create LSP specific syntax**:
  - crete usecases
  - navigate or select usecases
  - crete mock data
  - create asserts
  - inspect values
  - navigate through the callstack
- **Run usecases**: run code with mocked values

## Phase 8: Standard Library & Tooling (v0.19.0 - v0.21.0)
**Goal**: Implement and document a minimal viable standard library

### v0.19.0 - Standard Library Implementation
- **Standard Library**: 
  - Complete collection implementations
  - String manipulation functions
  - Math library
  - File I/O basics
  - Async/concurrency primitives
  - FFI (Foreign Function Interface) for C interop
- **Documentation**: Complete language guide and API docs
- **Examples**: Real-world example programs
- **Milestone**: Well-documented standard library and examples

### v0.20.0 - Optimization Pass
- **Constant Folding**: Compile-time expression evaluation
- **Dead Code Elimination**: Remove unused functions and types
- **Type Specialization**: Monomorphization of generics
- **Method Inlining**: Inline small methods for performance
- **Pipeline Optimization**: Optimize chained operations
- **Milestone**: Significant performance improvements on benchmarks

### v0.21.0 - Refinement

- **Documentation**: 
  - Complete language reference
  - Tutorial series
  - API documentation


---

## Progress Log

### 2025-10-20 - Variable Declarations Implemented
**Status**: v0.1.0 milestone completed

Implemented variable declarations in the compiler with full parser, AST, and interpreter support.

**Features Added:**
- **Syntax**: Variables declared with `name: value` (no type annotations yet)
- **Parser Enhancement**:
  - Added `PARSE_STATEMENT` state that unifies handling of:
    - Function declarations (`identifier : (params) block`)
    - Variable declarations (`identifier : value`)
    - Call expressions (`identifier(args)`)
  - Proper lookahead to distinguish statement types
- **AST Nodes**: Added `AST_VAR_DECL` and `NODE_VAR_DECL` node types
- **Interpreter**:
  - Simple array-based variable storage with linear lookup
  - Variables store String* pointers (all strings interned in string storage)
  - Supports string values (literals and variable references)
  - Variables are mutable by default
  - Function-local scope only
- **Variable References**: Can use variables in expressions (e.g., `print(message)`)
- **Test Coverage**: Added integration test `var_decl`

**Example:**
```suru
main: () {
    message: "Hello from a variable!\n"
    print(message)
}
```

**Not Included (Future Work):**
- Type annotations (explicit types)
- Global/file-scope constants
- Nested scopes/shadowing
- Numbers, booleans, or other value types

---

### 2025-10-21 - Boolean Expressions with Operators (v0.1.0 Progress)

**Status**: Boolean expression support added

Implemented boolean literals and logical operators with full expression tree parsing using the Shunting Yard algorithm.

**Features Added:**
- **Boolean Literals**: `true` and `false` keywords
- **Logical Operators**:
  - `not` (unary negation)
  - `and` (binary logical AND)
  - `or` (binary logical OR)
- **Expression Parsing**:
  - Implemented Shunting Yard algorithm for infix to postfix conversion
  - Stack-based expression tree building from postfix notation
  - Operator precedence: `not` (unary) > `and` > `or`
  - Handles complex nested expressions
- **AST Nodes**:
  - Added `AST_BOOLEAN_LITERAL`, `AST_NOT_EXPR`, `AST_AND_EXPR`, `AST_OR_EXPR`
  - Also added placeholders for future operators: `AST_PLUS_EXPR`, `AST_PIPE_EXPR`, `AST_NEGATE_EXPR`
- **Type System Foundation**:
  - Introduced `ValueType` enum to distinguish string and boolean values
  - Modified `Variable` struct to use tagged union for typed values
  - Updated variable storage/lookup to handle multiple types
- **Interpreter**:
  - Added `evaluate_expression()` function for recursive expression evaluation
  - Supports boolean literals, variable references, and logical operators
  - Extended `print()` to handle boolean values
- **Test Coverage**: Added integration tests `boolean_test` and `boolean_expr`

**Example:**
```suru
main: () {
    a: true
    b: false

    notA: not a              // false
    aAndB: a and b           // false
    aOrB: a or b             // true
    complex: not a or b and true  // false

    print(complex)
}
```

**Technical Details:**
- Shunting Yard algorithm converts infix expressions to postfix for easier tree construction
- Expression tree built using stack-based postfix evaluation
- All operators stored as specific node types (not generic operator nodes)

---

### 2025-10-23 - Pattern Matching Implementation (v0.2.0 Progress)

**Implemented**: Pattern matching for boolean and string values with wildcard support.

**Changes**:
- **AST** (src/ast.h, src/ast_builder.c):
  - Added `AST_MATCH_EXPR`, `AST_MATCH_ARM`, and `AST_MATCH_WILDCARD` node types
  - Updated AST builder to map new parse tree nodes to AST
  - Modified terminal node detection to include wildcard pattern

- **Parse Tree** (src/parse_tree.h):
  - Added `NODE_MATCH_EXPR`, `NODE_MATCH_ARM`, and `NODE_MATCH_WILDCARD` types

- **Parser** (src/parser.h, src/parser.c):
  - Added `PARSE_MATCH_EXPR` parser state
  - Modified `PARSE_EXPRESSION` to detect `match` keyword and delegate to match parser
  - Implemented match expression parsing:
    - Subject expression (identifier or literal)
    - Multiple match arms with patterns and expressions
    - Boolean patterns (`true`, `false`), string literal patterns, wildcard (`_`)
    - Reuses existing expression parsing for arm expressions

- **Interpreter** (src/interpreter.c):
  - Added `AST_MATCH_EXPR` case in `evaluate_expression()`
  - Pattern matching logic:
    - Evaluates subject expression
    - Iterates through arms to find first matching pattern
    - Supports boolean, string, and wildcard matching
    - Returns matched arm's expression value

**Integration Tests**:
- `integration_tests/match_bool/`: Tests boolean pattern matching
- `integration_tests/match_string/`: Tests string pattern matching with wildcard fallback and variable reassignment

**Test Results**: ✅ All 9 integration tests passing

**Examples**:
```suru
// Boolean match
isTrue: true
result: match isTrue {
    true: "Yes\n"
    false: "No\n"
}
print(result)  // Output: Yes

// String match with wildcard
day: "Monday"
result: match day {
    "Monday": "Yes, it's Monday\n"
    _: "No, maybe tomorrow\n"
}
print(result)  // Output: Yes, it's Monday
```

**Limitations**:
- Match expressions only supported in variable declarations (not as function arguments)
- Only boolean and string literal patterns supported (no type matching, destructuring, or guards yet)
- No nested match expressions

---

### 2025-01-24 - Match Statements Implementation

**Implemented**: Match statements for side-effect execution (complementing match expressions)

**Changes**:

- **AST & Parse Tree** (src/ast.h, src/parse_tree.h):
  - Added `AST_MATCH_STMT` and `NODE_MATCH_STMT` types
  - Match statements use same `NODE_MATCH_ARM` structure as expressions

- **Parser Framework** (src/parser.h):
  - Added `step` field to `ParserStackFrame` for improved state management
  - Updated `push_new_frame()` to accept step parameter for multi-stage parsing
  - All existing parser states updated to use step-based approach

- **Parser** (src/parser.c):
  - Added `PARSE_MATCH_STMT` parser state
  - Modified `PARSE_BLOCK` to detect `match` keyword at statement position
  - Implemented match statement parsing with step-based state machine:
    - Step 0: Create node and parse subject expression
    - Step 1: Expect opening brace `{`
    - Step 2: Parse match arms (pattern `:` statement)
  - Refactored `PARSE_MATCH_EXPR` to use consistent step-based approach
  - Pattern support: boolean, string literals, identifiers, wildcard (`_`)

- **AST Builder** (src/ast_builder.c):
  - Added `NODE_MATCH_STMT → AST_MATCH_STMT` mapping

- **Interpreter** (src/interpreter.c):
  - Implemented `execute_match_stmt()` function
  - Evaluates subject expression and matches patterns
  - Executes matching arm's statement (supports `AST_CALL_EXPR` and `AST_VAR_DECL`)
  - Returns 0 on success (no value propagation, unlike match expressions)
  - Updated `execute_block()` to handle `AST_MATCH_STMT`

- **Formatter** (src/formatter.c):
  - Added `NODE_MATCH_STMT` and related expression nodes to formatting cases

**Integration Tests**:
- `integration_tests/match_stmt/`: Tests boolean pattern matching with side effects

**Test Results**: ✅ All 10 integration tests passing

**Examples**:
```suru
// Match statement (executes for side effects, no return value)
main: () {
    someVal: true

    match someVal {
        true: print("Yes\n")
        false: print("No\n")
    }
    // Output: Yes
}

// String patterns with wildcard
main: () {
    day: "Monday"

    match day {
        "Monday": print("It's Monday!\n")
        "Friday": print("It's Friday!\n")
        _: print("It's another day\n")
    }
    // Output: It's Monday!
}
```

**Key Differences from Match Expressions**:
- Match statements execute for side effects (e.g., function calls)
- No return value (cannot be assigned to variables)
- Used at statement position in blocks
- Arms contain statements, not expressions
- Otherwise identical pattern matching semantics

**Architecture Improvements**:
- Step-based parser state machine provides clearer multi-stage parsing
- Consistent pattern between match expressions and statements
- Improved code maintainability and extensibility

---

### 2025-11-21 - Functions with Parameters and Return Values (v0.3.0 Milestone)

**Implemented**: Full function support with parameters, return statements, nested declarations, and symbol table management.

**Changes**:

- **Symbol Table** (NEW: src/symbol_table.h, src/symbol_table.c):
  - Added symbol table for tracking function definitions and scoping
  - Supports function parameter tracking and lookup
  - Foundation for lexical scoping implementation

- **AST** (src/ast.h, src/ast.c):
  - Added `AST_RETURN_STMT` node type for return statements
  - Extended function-related AST node structures

- **Parser** (src/parser.c, src/parser.h):
  - Function parameter parsing with parameter lists
  - Return statement parsing
  - Nested function declaration support

- **Interpreter** (src/interpreter.c, src/interpreter.h):
  - Function call implementation with argument passing
  - Return value propagation
  - Nested function scope management
  - Match expressions can now return values from function calls

- **Integration Tests**:
  - Reorganized all tests into `parse_*` and `run_*` variants
  - Added `parse_func_basic` / `run_func_basic`: Functions without parameters
  - Added `parse_func_params` / `run_func_params`: Functions with parameters and return values
  - Added `parse_func_nested` / `run_func_nested`: Nested function declarations with closures

**Examples**:
```suru
// Basic function
greet: () {
    print("Hello\n")
}

// Function with parameters and return value
isMonday: (val) {
    return match val {
        "Monday": true
        _: false
    }
}

// Nested functions
main: () {
    isItTrue: (val) {
        return match val {
            true: "it is true\n"
            false: "it is false\n"
        }
    }

    print(isItTrue(true))  // Output: it is true
}
```

---

### 2025-11-21 - LSP Server Foundation (v0.4.0 Milestone)

**Implemented**: Complete Language Server Protocol (LSP) server with JSON-RPC communication, capability negotiation, and text document synchronization.

**Changes**:

- **LSP Infrastructure** (NEW: lsp/json.h, lsp/json.c):
  - Custom JSON parser and serializer (no external dependencies)
  - Supports all JSON value types: null, bool, number, string, array, object
  - Arena-based allocation for zero-copy parsing
  - Proper string escaping and Unicode handling

- **JSON-RPC Protocol** (NEW: lsp/jsonrpc.h, lsp/jsonrpc.c):
  - JSON-RPC 2.0 message parsing (request, response, notification, error)
  - LSP wire protocol with Content-Length headers
  - stdio-based message I/O with proper CRLF line endings
  - Message serialization and deserialization

- **LSP Server** (NEW: lsp/server.h, lsp/server.c):
  - Server lifecycle management (initialize, initialized, shutdown, exit)
  - Document state tracking with URI-based storage
  - Text document synchronization (didOpen, didChange, didClose)
  - Arena-based memory management (main arena + temporary arena per message)
  - Request routing and handler dispatch

- **Main Entry Point** (src/main.c):
  - Added `suru lsp` command to start LSP server
  - Server runs on stdio for editor integration

- **Build System** (builder.c):
  - Updated to auto-discover source files in `lsp/` directory
  - Now compiles 18 source files (15 src + 3 lsp)

- **Integration Tests**:
  - Added `lsp_initialize`: Tests full lifecycle (initialize → initialized → shutdown → exit)
  - Added `lsp_did_open`: Tests document opening and tracking
  - All 24 integration tests passing (22 existing + 2 new LSP tests)

**Server Capabilities**:
- `textDocumentSync`: Full document synchronization
  - `openClose`: true
  - `change`: 1 (full sync)
- Server Info: "suru-lsp" v0.4.0

**Architecture Highlights**:
- No external dependencies (custom JSON parser)
- Memory-safe with arena allocation
- Clean separation: JSON → JSON-RPC → LSP layers
- Debug logging to stderr, protocol messages to stdout

**Usage**:
```bash
# Start LSP server
./tmpbuild/suru lsp

# Server listens on stdin, writes to stdout
# Ready for integration with VS Code, Neovim, etc.
```

---

### 2025-11-23 - LSP Semantic Tokens & Testing Infrastructure (v0.4.0 Progress)

**Implemented**: Semantic token support in LSP server, comprehensive testing infrastructure improvements, and logging utilities.

**Changes**:

- **LSP Semantic Tokens** (src/lsp/server.c):
  - Implemented `textDocument/semanticTokens/full` method
  - Token classification for Suru syntax elements (keywords, identifiers, strings, numbers, operators, etc.)
  - Token encoding using LSP's delta-based format (line, startChar, length, tokenType, tokenModifiers)
  - Integration with existing lexer for accurate tokenization
  - Support for all major Suru language constructs

- **Logging Infrastructure** (NEW: src/log.h, src/log.c):
  - Environment-based logging configuration via `SURU_LOG_FILE` and `SURU_LOG_LEVEL`
  - Log levels: DEBUG, INFO, ERROR, NONE
  - File-based logging with timestamps
  - Used throughout LSP server for debugging and diagnostics
  - Clean separation between LSP protocol messages (stdout) and debug logs (file)

- **String Builder Utility** (NEW: src/string_builder.h, src/string_builder.c):
  - Efficient string concatenation with dynamic buffer growth
  - Used for JSON response construction and LSP message formatting
  - Arena-compatible allocation
  - Helper functions: `sb_create()`, `sb_append()`, `sb_append_char()`, `sb_get_string()`

- **Integration Test System Migration**:
  - Converted all 24 integration tests from `command.txt` format to `test.sh` scripts
  - More flexible test execution with shell scripting
  - Better error handling and test isolation
  - Consistent test structure across all test cases
  - Tests include: format, parse_*, run_*, lsp_*, and syntax tests

- **New LSP Integration Test**:
  - Added `lsp_semantic_tokens`: Tests full semantic token generation
  - Includes Python decoder scripts (`decode_tokens.py`, `decode_new.py`) for verifying token output
  - Validates token types, positions, and encoding correctness


**Usage Examples**:
```bash
# Start LSP server with debug logging
export SURU_LOG_FILE=/tmp/suru.log
export SURU_LOG_LEVEL=DEBUG
./tmpbuild/suru lsp

# Request semantic tokens from editor
# (handled automatically by LSP client)
```

**Technical Details**:
- Semantic tokens use delta encoding for efficiency (line/column deltas instead of absolute positions)
- Token types mapped to LSP standard: keyword, function, variable, string, number, operator, etc.
- Lexer integration ensures tokens match actual source code positions

**Architecture Improvements**:
- Cleaner logging separation (protocol vs debug)
- More maintainable test infrastructure with shell scripts

---

### 2025-11-23 - LSP Diagnostics with Poll-Based Event Loop (v0.5.0 Progress)

**Implemented**: Real-time diagnostics with debouncing and non-blocking event loop using poll() for proper background processing.

**Changes**:

- **Parse Tree Caching** (src/lsp/server.c, src/lsp/server.h):
  - Added per-document parse tree caching to avoid redundant parsing
  - Cache stores: `cached_tree`, `cached_parser`, `parse_arena`, `string_arena`
  - Automatically invalidated on document updates
  - Reduces CPU usage during frequent edits
  - Enables fast semantic token generation from cached AST

- **Diagnostics System** (src/lsp/server.c):
  - Implemented `textDocument/publishDiagnostics` notification
  - Real-time parser error reporting with line/column positions
  - Converts parser errors to LSP diagnostic format
  - Severity levels (error, warning, info, hint)
  - Maximum 100 diagnostics per file with overflow warning
  - Diagnostics cleared on document close

- **Debouncing Implementation**:
  - 500ms debounce delay before publishing diagnostics after edits
  - Per-document debouncing with `last_change_time_ms` and `parse_pending` fields
  - Prevents excessive parsing during rapid typing
  - Configurable via `PARSE_DEBOUNCE_MS` constant

- **Poll-Based Main Loop** (src/lsp/server.c):
  - **Replaced blocking stdin reads with `poll()` system call**
  - Non-blocking event loop with 100ms timeout (`POLL_TIMEOUT_MS`)
  - Enables background processing during idle periods
  - **Solves critical issue**: Diagnostics now published even without incoming messages
  - Proper handling of piped input for testing (POLLHUP handling)
  - Error detection: POLLERR, POLLNVAL for unrecoverable errors
  - Disabled stdio buffering (`setvbuf(stdin, NULL, _IONBF, 0)`) to prevent poll/stdio interaction issues

- **Event Loop Architecture**:
  ```c
  while (!exit_requested) {
      poll(stdin, timeout=100ms)
      if (timeout) {
          // No messages - process pending diagnostics
          lsp_process_pending_diagnostics()
      } else if (data_available) {
          // Message arrived - read and process
          lsp_read_message()
          lsp_handle_message()
          lsp_process_pending_diagnostics()
      }
  }
  ```

- **Integration Tests**:
  - Added `lsp_diagnostics`: Tests debounced diagnostic publishing
  - Uses complex piped input with 600ms sleep to verify timeout handling
  - Validates diagnostic format, positions, and messages
  - Added `lsp_did_open`: Updated to test document synchronization

**Remaining Work for v0.5.0**:
- Multi-file diagnostic tracking (currently per-document only)
- Parser error recovery for better diagnostic quality
- Diagnostic quick fixes and code actions
- More comprehensive error messages with hints

