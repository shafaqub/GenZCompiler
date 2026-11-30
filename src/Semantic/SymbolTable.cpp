#include "SymbolTable.h"
#include <iostream>
#include <fstream>

using namespace std;


// ==========================================
// 1. CONSTRUCTOR
// ==========================================

SymbolTable::SymbolTable()
{
    scopeCount = 0;
    currentScopeId = -1;

    // Create the global scope.
    scopes[0].scopeId = 0;
    scopes[0].parentScopeId = -1;
    scopes[0].active = true;
    scopes[0].symbolCount = 0;

    scopeCount = 1;
    currentScopeId = 0;
}


// ==========================================
// 2. GET SCOPE
// ==========================================

Scope* SymbolTable::getScope(int scopeId)
{
    for (int i = 0; i < scopeCount; i++)
    {
        if (scopes[i].scopeId == scopeId)
        {
            return &scopes[i];
        }
    }

    return nullptr;
}


// ==========================================
// 3. SEARCH INSIDE ONE SCOPE
// ==========================================

Symbol* SymbolTable::searchInScope(
    int scopeId,
    const char* name)
{
    Scope* scope = getScope(scopeId);

    if (scope == nullptr)
    {
        return nullptr;
    }

    for (int i = 0; i < scope->symbolCount; i++)
    {
        if (strcmp(scope->symbols[i].name, name) == 0)
        {
            return &scope->symbols[i];
        }
    }

    return nullptr;
}


// ==========================================
// 4. ENTER A NEW SCOPE
// ==========================================


bool SymbolTable::enterScope()
{
    // Check whether the scope limit has been reached.
    if (scopeCount >= MAX_SCOPES)
    {
        return false;
    }

    // Verify that the current parent scope exists
    // and is active.
    Scope* parentScope = getScope(currentScopeId);

    if (parentScope == nullptr || !parentScope->active)
    {
        return false;
    }

    int newScopeId = scopeCount;

    // Initialize the new scope.
    scopes[newScopeId].scopeId = newScopeId;
    scopes[newScopeId].parentScopeId = currentScopeId;
    scopes[newScopeId].active = true;
    scopes[newScopeId].symbolCount = 0;

    // Make the new scope current.
    currentScopeId = newScopeId;

    scopeCount++;

    return true;
}


// ==========================================
// 5. EXIT CURRENT SCOPE
// ==========================================


bool SymbolTable::exitScope()
{
    // Global scope cannot be exited.
    if (currentScopeId == 0)
    {
        return false;
    }

    // Get the current scope.
    Scope* currentScope = getScope(currentScopeId);

    // Verify that the current scope exists and is active.
    if (currentScope == nullptr || !currentScope->active)
    {
        return false;
    }

    // Find the parent scope.
    int parentId = currentScope->parentScopeId;

    Scope* parentScope = getScope(parentId);

    // Parent must exist and be active.
    if (parentScope == nullptr || !parentScope->active)
    {
        return false;
    }

    // Mark current scope as inactive.
    currentScope->active = false;

    // Return to parent scope.
    currentScopeId = parentId;

    return true;
}



// ==========================================
// 6. GET CURRENT SCOPE ID
// ==========================================

int SymbolTable::getCurrentScopeId()
{
    return currentScopeId;
}


// ==========================================
// 7. DUPLICATE DECLARATION CHECK
// ==========================================

bool SymbolTable::isDeclaredInCurrentScope(
    const char* name)
{
    return searchInScope(currentScopeId, name) != nullptr;
}


// ==========================================
// 8. GENERAL SYMBOL INSERTION
// ==========================================

bool SymbolTable::insertSymbol(const Symbol& symbol)
{
    Scope* currentScope = getScope(currentScopeId);

    if (currentScope == nullptr)
    {
        return false;
    }

    // Check for duplicate declaration
    // in the current scope only.
    if (isDeclaredInCurrentScope(symbol.name))
    {
        return false;
    }

    if (currentScope->symbolCount >= MAX_SYMBOLS_PER_SCOPE)
    {
        return false;
    }

    Symbol newSymbol = symbol;

    newSymbol.scopeId = currentScopeId;

    currentScope->symbols[currentScope->symbolCount] = newSymbol;

    currentScope->symbolCount++;

    return true;
}


// ==========================================
// 9. INSERT PROGRAM NAME
// ==========================================

bool SymbolTable::insertProgram(const Program* program)
{
    if (program == nullptr)
    {
        return false;
    }

    Symbol symbol;

    strcpy_s(symbol.name, MAX_NAME_LENGTH, program->programName);

    symbol.kind = SYMBOL_PROGRAM;
    symbol.dataType = TYPE_EMPTY;

    symbol.initialized = true;
    symbol.isMutable = false;

    symbol.declarationLocation = program->location;

    return insertSymbol(symbol);
}


// ==========================================
// 10. INSERT VARIABLE
// ==========================================

bool SymbolTable::insertVariable(
    const char* name,
    DataType type,
    bool initialized,
    SourceLocation location)
{
    Symbol symbol;

    strcpy_s(symbol.name, MAX_NAME_LENGTH, name);

    symbol.kind = SYMBOL_VARIABLE;
    symbol.dataType = type;

    symbol.initialized = initialized;
    symbol.isMutable = true;

    symbol.declarationLocation = location;

    return insertSymbol(symbol);
}


// ==========================================
// 11. INSERT CONSTANT
// ==========================================

bool SymbolTable::insertConstant(
    const char* name,
    DataType type,
    bool initialized,
    SourceLocation location)
{
    Symbol symbol;

    strcpy_s(symbol.name, MAX_NAME_LENGTH, name);

    symbol.kind = SYMBOL_CONSTANT;
    symbol.dataType = type;

    symbol.initialized = initialized;
    symbol.isMutable = false;

    symbol.declarationLocation = location;

    return insertSymbol(symbol);
}


// ==========================================
// 12. INSERT FUNCTION PARAMETER
// ==========================================

bool SymbolTable::insertParameter(
    const char* name,
    DataType type,
    SourceLocation location)
{
    Symbol symbol;

    strcpy_s(symbol.name, MAX_NAME_LENGTH, name);

    symbol.kind = SYMBOL_PARAMETER;
    symbol.dataType = type;

    // Parameters are initialized when
    // the function is called.
    symbol.initialized = true;

    symbol.isMutable = true;

    symbol.declarationLocation = location;

    return insertSymbol(symbol);
}


// ==========================================
// 13. INSERT FUNCTION SIGNATURE
// ==========================================

bool SymbolTable::insertFunction(
    const FunctionDecl* function)
{
    if (function == nullptr)
    {
        return false;
    }

    if (function->parameterCount > MAX_FUNCTION_PARAMETERS)
    {
        return false;
    }

    Symbol symbol;

    strcpy_s(
        symbol.name,
        MAX_NAME_LENGTH,
        function->functionName
    );

    symbol.kind = SYMBOL_FUNCTION;

    symbol.dataType = function->returnType;
    symbol.returnType = function->returnType;

    symbol.initialized = true;
    symbol.isMutable = false;

    symbol.parameterCount = function->parameterCount;

    symbol.declarationLocation = function->location;

    for (int i = 0; i < function->parameterCount; i++)
    {
        symbol.parameterTypes[i] =
            function->parameters[i].dataType;
    }

    return insertSymbol(symbol);
}


// ==========================================
// 14. SYMBOL LOOKUP
// ==========================================

LookupStatus SymbolTable::lookup(
    const char* name,
    Symbol*& result)
{
    result = nullptr;

    int scopeId = currentScopeId;

    // Search current scope and parent scopes.
    while (scopeId != -1)
    {
        Scope* scope = getScope(scopeId);

        if (scope == nullptr)
        {
            break;
        }

        Symbol* found = searchInScope(scopeId, name);

        if (found != nullptr)
        {
            result = found;
            return LOOKUP_FOUND;
        }

        scopeId = scope->parentScopeId;
    }

    // The symbol was not found in any
    // currently accessible scope.
    // Check whether it existed in an
    // inactive scope.
    for (int i = 0; i < scopeCount; i++)
    {
        if (!scopes[i].active)
        {
            Symbol* found = searchInScope(
                scopes[i].scopeId,
                name
            );

            if (found != nullptr)
            {
                return LOOKUP_INACCESSIBLE;
            }
        }
    }

    return LOOKUP_NOT_FOUND;
}
// SYMBOL LOOKUP GLOBAL
LookupStatus SymbolTable::lookupGlobal(
    const char* name,
    Symbol*& result)
{
    result = nullptr;

    if (name == nullptr)
    {
        return LOOKUP_NOT_FOUND;
    }

    // Scope 0 is the global scope.
    result = searchInScope(0, name);

    if (result != nullptr)
    {
        return LOOKUP_FOUND;
    }

    return LOOKUP_NOT_FOUND;
}
bool SymbolTable::markInitialized(const char* name)
{
    if (name == nullptr)
    {
        return false;
    }

    Symbol* sym = nullptr;
    LookupStatus status = lookup(name, sym);

    if (status == LOOKUP_FOUND)
    {
        sym->initialized = true;
        return true;
    }

    return false;
}

// ==========================================
// 15. PRINT CURRENT SCOPE
// ==========================================

void SymbolTable::printCurrentScope()
{
    Scope* scope = getScope(currentScopeId);

    if (scope == nullptr)
    {
        cout << "Scope not found.\n";
        return;
    }

    cout << "\nCurrent Scope ID: "
        << scope->scopeId << "\n";

    for (int i = 0; i < scope->symbolCount; i++)
    {
        Symbol& symbol = scope->symbols[i];

        cout << "Name: " << symbol.name
            << " | Type: " << symbol.dataType
            << " | Kind: " << symbol.kind
            << " | Initialized: " << symbol.initialized
            << " | Mutable: " << symbol.isMutable
            << "\n";
    }
}


// ==========================================
// 16. PRINT ALL ACTIVE SCOPES
// ==========================================

void SymbolTable::printAllActiveScopes()
{
    cout << "\n========== ACTIVE SCOPES ==========\n";

    for (int i = 0; i < scopeCount; i++)
    {
        if (scopes[i].active)
        {
            cout << "\nScope ID: " << scopes[i].scopeId
                << " | Parent: "
                << scopes[i].parentScopeId << "\n";

            for (int j = 0; j < scopes[i].symbolCount; j++)
            {
                cout << "  "
                    << scopes[i].symbols[j].name
                    << "\n";
            }
        }
    }
}
// ==========================================
// 17. SAVE COMPLETE SYMBOL TABLE TO FILE
// ==========================================

void SymbolTable::saveToFile(const string& fileName) const
{
    // Open in default mode to overwrite previous contents.
    ofstream outFile(fileName);

    if (!outFile.is_open())
    {
        cout << "Warning: Could not save symbol table to "
             << fileName << "\n";
        return;
    }

    outFile << "================ AERIS SYMBOL TABLE ================\n\n";

    outFile << "Scope ID\tParent ID\tName\t\tKind\t\tType"
            << "\tInitialized\tMutable\n";

    outFile << "--------------------------------------------------------------------------\n";

    for (int i = 0; i < scopeCount; i++)
    {
        // Include inactive scopes so function and local
        // declarations are not lost after scope exit.
        for (int j = 0; j < scopes[i].symbolCount; j++)
        {
            const Symbol& symbol = scopes[i].symbols[j];

            const char* kindName = "UNKNOWN";

            switch (symbol.kind)
            {
                case SYMBOL_PROGRAM:
                    kindName = "PROGRAM";
                    break;

                case SYMBOL_VARIABLE:
                    kindName = "VARIABLE";
                    break;

                case SYMBOL_CONSTANT:
                    kindName = "CONSTANT";
                    break;

                case SYMBOL_FUNCTION:
                    kindName = "FUNCTION";
                    break;

                case SYMBOL_PARAMETER:
                    kindName = "PARAMETER";
                    break;
            }

            outFile << symbol.scopeId << "\t\t"
                    << scopes[i].parentScopeId << "\t\t"
                    << symbol.name << "\t\t"
                    << kindName << "\t\t"
                    << static_cast<int>(symbol.dataType) << "\t\t"
                    << (symbol.initialized ? "Yes" : "No") << "\t\t"
                    << (symbol.isMutable ? "Yes" : "No")
                    << "\n";
        }
    }

    outFile << "\n=====================================================\n";

    outFile.close();

    cout << "\nSemantic symbol table saved to: "
         << fileName << "\n";
}