#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include <string>
#include <vector>
#include <unordered_map>

#include "../ast/AST.h"

// Different kinds of symbols supported by AERIS.
enum class SymbolKind
{
    VARIABLE,
    CONSTANT,
    PARAMETER,
    FUNCTION
};

// Information stored for each declared symbol.
struct Symbol
{
    std::string name;
    DataType dataType;
    SymbolKind kind;

    // Used when the symbol represents a function.
    std::vector<DataType> parameterTypes;

    int line;
    int column;

    Symbol()
    {
        dataType = TYPE_WHOLE;
        kind = SymbolKind::VARIABLE;
        line = 0;
        column = 0;
    }
};

class SymbolTable
{
private:

    // Each map represents one scope.
    // The first scope is the global scope.
    std::vector<std::unordered_map<std::string, Symbol>> scopes;

public:

    // Creates the global scope.
    SymbolTable();

    // Opens a new nested scope.
    void enterScope();

    // Closes the current scope.
    void exitScope();

    // Adds a symbol to the current scope.
    // Returns false if the name is already declared in that scope.
    bool declare(const Symbol& symbol);

    // Searches the current scope and then its parent scopes.
    const Symbol* lookup(const std::string& name) const;

    // Searches only the current scope.
    const Symbol* lookupCurrentScope(const std::string& name) const;

    // Returns the current nesting depth.
    int scopeDepth() const;
};

#endif
