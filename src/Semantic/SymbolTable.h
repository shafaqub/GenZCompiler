
#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include "../ast/AST.h"
#include <cstring>
#include <string>

// ==========================================
// 1. CONSTANTS
// ==========================================

const int MAX_SCOPES = 100;
const int MAX_SYMBOLS_PER_SCOPE = 100;
const int MAX_FUNCTION_PARAMETERS = 20;


// ==========================================
// 2. SYMBOL KIND
// ==========================================

enum SymbolKind
{
    SYMBOL_PROGRAM,
    SYMBOL_VARIABLE,
    SYMBOL_CONSTANT,
    SYMBOL_FUNCTION,
    SYMBOL_PARAMETER
};


// ==========================================
// 3. SYMBOL STRUCTURE
// ==========================================

struct Symbol
{
    char name[MAX_NAME_LENGTH];

    SymbolKind kind;
    DataType dataType;

    int scopeId;

    bool initialized;
    bool isMutable;

    // Function information
    int parameterCount;
    DataType parameterTypes[MAX_FUNCTION_PARAMETERS];
    DataType returnType;

    SourceLocation declarationLocation;

    Symbol()
    {
        name[0] = '\0';

        kind = SYMBOL_VARIABLE;
        dataType = TYPE_EMPTY;

        scopeId = -1;

        initialized = false;
        isMutable = true;

        parameterCount = 0;

        returnType = TYPE_EMPTY;

        for (int i = 0; i < MAX_FUNCTION_PARAMETERS; i++)
        {
            parameterTypes[i] = TYPE_EMPTY;
        }
    }
};


// ==========================================
// 4. SCOPE STRUCTURE
// ==========================================

struct Scope
{
    int scopeId;
    int parentScopeId;

    bool active;

    Symbol symbols[MAX_SYMBOLS_PER_SCOPE];
    int symbolCount;

    Scope()
    {
        scopeId = -1;
        parentScopeId = -1;

        active = false;

        symbolCount = 0;
    }
};


// ==========================================
// 5. LOOKUP RESULT
// ==========================================

enum LookupStatus
{
    LOOKUP_FOUND,
    LOOKUP_NOT_FOUND,
    LOOKUP_INACCESSIBLE
};


// ==========================================
// 6. SYMBOL TABLE CLASS
// ==========================================

class SymbolTable
{
private:

    Scope scopes[MAX_SCOPES];

    int scopeCount;
    int currentScopeId;

    // Finds a scope using its ID.
    Scope* getScope(int scopeId);

    // Searches only inside one scope.
    Symbol* searchInScope(int scopeId, const char* name);

public:

    SymbolTable();

    // Scope management
    bool enterScope();
    bool exitScope();

    int getCurrentScopeId();

    // General symbol insertion
    bool insertSymbol(const Symbol& symbol);

    // Specific symbol insertion
    bool insertProgram(const Program* program);

    bool insertVariable(
        const char* name,
        DataType type,
        bool initialized,
        SourceLocation location
    );

    bool insertConstant(
        const char* name,
        DataType type,
        bool initialized,
        SourceLocation location
    );

    bool insertParameter(
        const char* name,
        DataType type,
        SourceLocation location
    );

    bool insertFunction(
        const FunctionDecl* function
    );

    // Symbol lookup
    LookupStatus lookup(
        const char* name,
        Symbol*& result
    );
    LookupStatus lookupGlobal(
        const char* name,
        Symbol*& result
    );
    // Marks an existing symbol as initialized (e.g., after valid assignment)
    bool markInitialized(const char* name);

    // Duplicate declaration detection
    bool isDeclaredInCurrentScope(const char* name);

    // Utility
    void printCurrentScope();
    void printAllActiveScopes();

    // Save the complete symbol table to a file.
    void saveToFile(const std::string& fileName) const;
};

#endif
