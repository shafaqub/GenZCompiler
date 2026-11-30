#include "symbol_table.h"

using namespace std;

// =========================================
// 1. CONSTRUCTOR
// =========================================

SymbolTable::SymbolTable()
{
    // Every program starts with a global scope.
    scopes.push_back(unordered_map<string, Symbol>());
}


// =========================================
// 2. ENTER SCOPE
// =========================================

void SymbolTable::enterScope()
{
    scopes.push_back(unordered_map<string, Symbol>());
}


// =========================================
// 3. EXIT SCOPE
// =========================================

void SymbolTable::exitScope()
{
    // Never remove the global scope.
    if (scopes.size() > 1)
    {
        scopes.pop_back();
    }
}


// =========================================
// 4. DECLARE SYMBOL
// =========================================

bool SymbolTable::declare(const Symbol& symbol)
{
    if (scopes.empty() || symbol.name.empty())
    {
        return false;
    }

    // A name cannot be declared twice in the same scope.
    auto& currentScope = scopes.back();

    if (currentScope.find(symbol.name) != currentScope.end())
    {
        return false;
    }

    currentScope.emplace(symbol.name, symbol);

    return true;
}


// =========================================
// 5. LOOKUP SYMBOL
// =========================================

const Symbol* SymbolTable::lookup(const string& name) const
{
    // Search from the innermost scope outward.
    for (auto scope = scopes.rbegin(); scope != scopes.rend(); ++scope)
    {
        auto found = scope->find(name);

        if (found != scope->end())
        {
            return &found->second;
        }
    }

    return nullptr;
}


// =========================================
// 6. LOOKUP CURRENT SCOPE
// =========================================

const Symbol* SymbolTable::lookupCurrentScope(const string& name) const
{
    if (scopes.empty())
    {
        return nullptr;
    }

    const auto& currentScope = scopes.back();

    auto found = currentScope.find(name);

    if (found != currentScope.end())
    {
        return &found->second;
    }

    return nullptr;
}


// =========================================
// 7. GET SCOPE DEPTH
// =========================================

int SymbolTable::scopeDepth() const
{
    if (scopes.empty())
    {
        return 0;
    }

    // Global scope has depth zero.
    return static_cast<int>(scopes.size()) - 1;
}
