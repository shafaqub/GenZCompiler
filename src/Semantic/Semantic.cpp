#include "Semantic.h"
#include "../errors/error_codes.h"
#include <iostream>
#include <cstring>

using namespace std;


// =========================================
// 1. CONSTRUCTOR
// =========================================

SemanticAnalyzer::SemanticAnalyzer(ErrorHandler& handler)
    : errorHandler(handler)
{
    currentExprType = TYPE_EMPTY;
    loopDepth = 0;
    currentFunctionReturnType = TYPE_EMPTY;
    analyzingFunction = false;
}

// Sends semantic errors to the shared compiler error handler.
void SemanticAnalyzer::reportSemanticError(
    const string& code,
    const string& message,
    int line,
    int column,
    const string& foundToken
)
{
    errorHandler.addDiagnostic(
        code,
        "semantic",
        message,
        line,
        column,
        foundToken
    );
}

// =========================================
// 2. MAIN ENTRY POINT
// =========================================



void SemanticAnalyzer::analyzeProgram(Program* program)
{
    if (program == nullptr)
    {
        cout << "Program error: Cannot analyze a null program.\n";
        return;
    }

    // Validate the program name.
    if (program->programName[0] == '\0')
    {
        cout << "Program error: Program name cannot be empty.\n";
        return;
    }

    // Register the program name in the global scope.
    if (!symbolTable.insertProgram(program))
    {
        cout << "Program error: Could not register program name '"
             << program->programName
             << "' at line "
             << program->location.line
             << ", column "
             << program->location.column
             << ".\n";

        return;
    }

    // STEP 1: Register global variables and constants.
    analyzeGlobalDeclarations(program);

    // STEP 2: Register function signatures and analyze
    // function bodies. Keep your completed Step 11
    // two-pass implementation here.
    analyzeFunctions(program);

    // STEP 3: Analyze the mandatory main block.
    analyzeMainBlock(program);

    // STEP 4: Save the complete semantic symbol table.
    symbolTable.saveToFile("src/output/symboltable.txt");
}



// =========================================
// 3. GLOBAL DECLARATIONS
// =========================================

void SemanticAnalyzer::analyzeGlobalDeclarations(
    Program* program)
{
    for (int i = 0; i < program->globalCount; i++)
    {
        analyzeStatement(program->globalDeclarations[i]);
    }
}


// =========================================
// 4. FUNCTION DECLARATIONS
// =========================================


void SemanticAnalyzer::analyzeFunctions(Program* program)
{
    if (program == nullptr)
    {
        return;
    }

    // Stores which function declarations were
    // successfully registered.
    bool registered[MAX_FUNCTIONS] = { false };


    // =================================================
    // PASS 1: REGISTER ALL FUNCTION SIGNATURES
    // =================================================

    for (int i = 0; i < program->functionCount; i++)
    {
        FunctionDecl* function = program->functions[i];

        if (function == nullptr)
        {
            continue;
        }

        bool validFunction = true;

        // 1. Validate function name.
        if (function->functionName[0] == '\0')
        {
            cout << "Function error: Function name cannot "
                 << "be empty at line "
                 << function->location.line
                 << ".\n";

            validFunction = false;
        }

        // 2. Validate parameter count.
        if (function->parameterCount < 0 ||
            function->parameterCount > MAX_PARAMETERS ||
            function->parameterCount > MAX_FUNCTION_PARAMETERS)
        {
            cout << "Function error: Invalid parameter count "
                 << "for function "
                 << function->functionName << ".\n";

            validFunction = false;
        }

        // 3. Validate return type.
        if (function->returnType < TYPE_WHOLE ||
            function->returnType > TYPE_EMPTY)
        {
            cout << "Function error: Invalid return type "
                 << "for function "
                 << function->functionName << ".\n";

            validFunction = false;
        }

        // 4. Validate parameter names and types.
        if (function->parameterCount >= 0 &&
            function->parameterCount <= MAX_PARAMETERS &&
            function->parameterCount <= MAX_FUNCTION_PARAMETERS)
        {
            for (int j = 0; j < function->parameterCount; j++)
            {
                Parameter& parameter = function->parameters[j];

                // Check for an empty parameter name.
                if (parameter.name[0] == '\0')
                {
                    cout << "Function error: Empty parameter "
                         << "name in function "
                         << function->functionName << ".\n";

                    validFunction = false;
                }

                // Check whether the parameter type is valid.
                if (parameter.dataType < TYPE_WHOLE ||
                    parameter.dataType > TYPE_EMPTY)
                {
                    cout << "Function error: Invalid parameter "
                         << "type in function "
                         << function->functionName << ".\n";

                    validFunction = false;
                }

                // Check for duplicate parameter names.
                for (int k = 0; k < j; k++)
                {
                    if (strcmp(
                        parameter.name,
                        function->parameters[k].name) == 0)
                    {
                        reportSemanticError(
                            ErrorCodes::M002,
                            "Duplicate parameter name '" + string(parameter.name) +
                            "' in function '" + string(function->functionName) + "'.",
                            function->location.line,
                            function->location.column,
                            parameter.name
                        );

                        validFunction = false;
                        break;
                    }
                }
            }
        }

        // Do not register an invalid function declaration.
        if (!validFunction)
        {
            continue;
        }

        // 5. Check whether the function name already exists
        //    in the global scope.
        if (symbolTable.isDeclaredInCurrentScope(
            function->functionName))
        {
            reportSemanticError(
                ErrorCodes::M002,
                "Duplicate function or global declaration '" +
                string(function->functionName) + "'.",
                function->location.line,
                function->location.column,
                function->functionName
            );

            continue;
        }

        // 6. Insert the complete function signature.
        if (symbolTable.insertFunction(function))
        {
            registered[i] = true;
        }
        else
        {
            cout << "Function error: Could not register function "
                 << function->functionName << ".\n";
        }
    }


    // =================================================
    // PASS 2: ANALYZE FUNCTION BODIES
    // =================================================

    for (int i = 0; i < program->functionCount; i++)
    {
        // Analyze only successfully registered functions.
        if (!registered[i])
        {
            continue;
        }

        FunctionDecl* function = program->functions[i];

        if (function == nullptr)
        {
            continue;
        }

        // 1. Create a separate function scope.
        if (!symbolTable.enterScope())
        {
            cout << "Maximum scope limit reached while "
                 << "analyzing function "
                 << function->functionName << ".\n";

            continue;
        }

        // 2. Insert function parameters into this scope.
        for (int j = 0; j < function->parameterCount; j++)
        {
            Parameter& parameter = function->parameters[j];

            if (!symbolTable.insertParameter(
                parameter.name,
                parameter.dataType,
                function->location))
            {
                reportSemanticError(
                    ErrorCodes::M002,
                    "Duplicate parameter declaration '" + string(parameter.name) +
                    "' in function '" + function->functionName + "'.",
                    function->location.line,
                    function->location.column,
                    parameter.name
                );
            }
        }

        // 3. Analyze the function body using the
        //    already-created function scope.
        // Set the current function's return information.
        currentFunctionReturnType = function->returnType;
        analyzingFunction = true;

        // Analyze the function body in its existing function scope.
        analyzeBlock(function->body, false);

        // Check return completeness for non-empty functions.
        if (function->returnType != TYPE_EMPTY)
        {
            if (!blockAlwaysReturns(function->body))
            {
                reportSemanticError(
                    ErrorCodes::M012,
                    "Function '" + string(function->functionName) +
                    "' may finish without returning a value.",
                    function->location.line,
                    function->location.column,
                    function->functionName
                );
            }
        }

        // Reset function context.
        analyzingFunction = false;
        currentFunctionReturnType = TYPE_EMPTY;

        // 4. Exit the function scope.
        symbolTable.exitScope();
    }
}




// =========================================
// 5. MAIN BLOCK
// =========================================


void SemanticAnalyzer::analyzeMainBlock(Program* program)
{
    if (program == nullptr)
    {
        return;
    }

    // The main block is mandatory.
    if (program->mainBlock == nullptr)
    {
        reportSemanticError(
            ErrorCodes::M018,
            "Mandatory maincharacter block is missing.",
            program->location.line,
            program->location.column,
            "maincharacter"
        );
        return;
    }

    // Create a separate scope for the main block.
    if (!symbolTable.enterScope())
    {
        cout << "Maximum scope limit reached while "
             << "creating main scope.\n";
        return;
    }

    // Analyze statements inside maincharacter.
    analyzeBlock(program->mainBlock, false);

    // Exit main scope.
    symbolTable.exitScope();
}




// =========================================
// 6. BLOCK TRAVERSAL
// =========================================


void SemanticAnalyzer::analyzeBlock(
    BlockStmt* block,
    bool createScope)
{
    if (block == nullptr)
    {
        return;
    }

    // Create a new scope when required.
    if (createScope)
    {
        if (!symbolTable.enterScope())
        {
            cout << "Maximum scope limit reached.\n";
            return;
        }
    }

    // Analyze every statement inside this block.
    for (int i = 0; i < block->statementCount; i++)
    {
        analyzeStatement(block->statements[i]);
    }

    // Return to the parent scope.
    if (createScope)
    {
        symbolTable.exitScope();
    }
}



// =========================================
// 7. STATEMENT DISPATCHER
// =========================================

void SemanticAnalyzer::analyzeStatement(Stmt* statement)
{
    if (statement == 0)
        return;

    if (VariableDecl* node =
        dynamic_cast<VariableDecl*>(statement))
    {
        analyzeVariableDeclaration(node);
    }

    else if (ConstantDecl* node =
        dynamic_cast<ConstantDecl*>(statement))
    {
        analyzeConstantDeclaration(node);
    }

    else if (AssignmentStmt* node =
        dynamic_cast<AssignmentStmt*>(statement))
    {
        analyzeAssignment(node);
    }

    else if (PrintStmt* node =
        dynamic_cast<PrintStmt*>(statement))
    {
        analyzePrintStatement(node);
    }

    else if (InputStmt* node =
        dynamic_cast<InputStmt*>(statement))
    {
        analyzeInputStatement(node);
    }

    else if (ExprStmt* node =
        dynamic_cast<ExprStmt*>(statement))
    {
        analyzeFunctionCallStatement(node);
    }

    else if (ReturnStmt* node =
        dynamic_cast<ReturnStmt*>(statement))
    {
        analyzeReturnStatement(node);
    }

    else if (IfStmt* node =
        dynamic_cast<IfStmt*>(statement))
    {
        analyzeIfStatement(node);
    }

    else if (WhileStmt* node =
        dynamic_cast<WhileStmt*>(statement))
    {
        analyzeWhileStatement(node);
    }

    else if (ForStmt* node =
        dynamic_cast<ForStmt*>(statement))
    {
        analyzeForStatement(node);
    }
    else if (BreakStmt* node =
        dynamic_cast<BreakStmt*>(statement))
    {
        analyzeBreakStatement(node);
    }

    else if (ContinueStmt* node =
        dynamic_cast<ContinueStmt*>(statement))
    {
        analyzeContinueStatement(node);
    }

    else if (BlockStmt* node =
        dynamic_cast<BlockStmt*>(statement))
    {
        analyzeBlock(node);
    }

    
}

// ==========================================
// VARIABLE & CONSTANT DECLARATIONS
// ==========================================

void SemanticAnalyzer::analyzeVariableDeclaration(VariableDecl* declaration)
{
    if (declaration == nullptr)
    {
        return;
    }

    if (symbolTable.isDeclaredInCurrentScope(declaration->name))
    {
        reportSemanticError(
            ErrorCodes::M002,
            "Duplicate variable declaration '" +
            string(declaration->name) + "'.",
            declaration->location.line,
            declaration->location.column,
            declaration->name
        );
        return;
    }

    bool initialized = false;

    if (declaration->initializer != nullptr)
    {
        analyzeExpression(declaration->initializer);
        DataType initType = currentExprType;

        if (!isEmptyType(initType))
        {
            if (!areTypesCompatible(declaration->dataType, initType))
            {
                reportSemanticError(
                    ErrorCodes::M003,
                    "Initializer type does not match the declared type of variable '" +
                    string(declaration->name) + "'.",
                    declaration->location.line,
                    declaration->location.column,
                    declaration->name
                );
            }
            else
            {
                initialized = true;
            }
        }
    }

    symbolTable.insertVariable(
        declaration->name,
        declaration->dataType,
        initialized,
        declaration->location
    );
}

void SemanticAnalyzer::analyzeConstantDeclaration(ConstantDecl* declaration)
{
    if (declaration == nullptr)
    {
        return;
    }

    if (symbolTable.isDeclaredInCurrentScope(declaration->name))
    {
        reportSemanticError(
            ErrorCodes::M002,
            "Duplicate constant declaration '" +
            string(declaration->name) + "'.",
            declaration->location.line,
            declaration->location.column,
            declaration->name
        );
        return;
    }

    bool initialized = false;

    if (declaration->initializer != nullptr)
    {
        analyzeExpression(declaration->initializer);
        DataType initType = currentExprType;

        if (!isEmptyType(initType))
        {
            if (!areTypesCompatible(declaration->dataType, initType))
            {
                reportSemanticError(
                    ErrorCodes::M003,
                    "Initializer type does not match the declared type of constant '" +
                    string(declaration->name) + "'.",
                    declaration->location.line,
                    declaration->location.column,
                    declaration->name
                );
            }
            else
            {
                initialized = true;
            }
        }
    }
    else
    {
        reportSemanticError(
            ErrorCodes::M017,
            "Constant '" + string(declaration->name) +
            "' must have an initializer.",
            declaration->location.line,
            declaration->location.column,
            declaration->name
        );
    }

    symbolTable.insertConstant(
        declaration->name,
        declaration->dataType,
        initialized,
        declaration->location
    );
}
// ==========================================
// FUNCTION CALL VALIDATION
// ==========================================

void SemanticAnalyzer::validateFunctionCall(
    FunctionCallExpr* call)
{
    if (call == nullptr)
    {
        currentExprType = TYPE_EMPTY;
        return;
    }

    // Search only the global scope for the function.
    Symbol* functionSymbol = nullptr;

    LookupStatus status =
        symbolTable.lookupGlobal(
            call->functionName,
            functionSymbol
        );

    // M008: Function not declared.
    if (status != LOOKUP_FOUND ||
        functionSymbol == nullptr ||
        functionSymbol->kind != SYMBOL_FUNCTION)
    {
        reportSemanticError(
            ErrorCodes::M008,
            "Function '" + string(call->functionName) + "' is not declared.",
            call->location.line,
            call->location.column,
            call->functionName
        );

        currentExprType = TYPE_EMPTY;

        // Still visit the arguments so their expressions
        // can be checked independently.
        for (int i = 0; i < call->argumentCount; i++)
        {
            analyzeExpression(call->arguments[i]);
        }

        return;
    }

    // M009: Incorrect number of arguments.
    if (call->argumentCount != functionSymbol->parameterCount)
    {
        reportSemanticError(
            ErrorCodes::M009,
            "Function '" + string(call->functionName) +
            "' expects " + to_string(functionSymbol->parameterCount) +
            " argument(s), but " + to_string(call->argumentCount) +
            " provided.",
            call->location.line,
            call->location.column,
            call->functionName
        );
    }

    // Evaluate and validate every supplied argument.
    for (int i = 0; i < call->argumentCount; i++)
    {
        analyzeExpression(call->arguments[i]);

        DataType argumentType = currentExprType;

        // Only compare arguments that have a corresponding
        // parameter in the registered function signature.
        if (i < functionSymbol->parameterCount)
        {
            DataType expectedType =
                functionSymbol->parameterTypes[i];

            if (!isEmptyType(argumentType) &&
                argumentType != expectedType)
            {
                // M010: Function argument type mismatch.
                reportSemanticError(
                    ErrorCodes::M010,
                    "Argument " + to_string(i + 1) +
                    " of function '" + call->functionName +
                    "' has an incorrect type.",
                    call->location.line,
                    call->location.column,
                    call->functionName
                );
            }
        }
    }

    // The call expression has the function's return type.
    currentExprType = functionSymbol->returnType;
}

// ==========================================
//  EXPRESSION & OPERATOR VALIDATION
// ==========================================

void SemanticAnalyzer::analyzeExpression(Expr* expression)
{
    currentExprType = TYPE_EMPTY;

    if (expression == nullptr)
    {
        return;
    }

    // 1. Literals
    if (LiteralExpr* lit = dynamic_cast<LiteralExpr*>(expression))
    {
        if (lit->literalType == LITERAL_WHOLE)      currentExprType = TYPE_WHOLE;
        else if (lit->literalType == LITERAL_DECIMAL)   currentExprType = TYPE_DECIMAL;
        else if (lit->literalType == LITERAL_VIBECHECK) currentExprType = TYPE_VIBECHECK;
        else if (lit->literalType == LITERAL_LETTER)    currentExprType = TYPE_LETTER;
        else if (lit->literalType == LITERAL_TEXT)      currentExprType = TYPE_TEXT;
        return;
    }

    // 2. Identifiers (lookup + initialization check)
    if (IdentifierExpr* id = dynamic_cast<IdentifierExpr*>(expression))
    {
        Symbol* sym = nullptr;
        LookupStatus status = symbolTable.lookup(id->name, sym);

        if (status == LOOKUP_NOT_FOUND)
        {
            reportSemanticError(
                ErrorCodes::M001,
                "Undeclared variable '" + string(id->name) +
                "' used in an expression.",
                id->location.line,
                id->location.column,
                id->name
            );
            return;
        }

        if (status == LOOKUP_INACCESSIBLE)
        {
            reportSemanticError(
                ErrorCodes::M007,
                "Variable '" + string(id->name) +
                "' is outside its accessible scope.",
                id->location.line,
                id->location.column,
                id->name
            );
            return;
        }
        if (!sym->initialized)
        {
            reportSemanticError(
                ErrorCodes::M015,
                "Variable '" + string(id->name) +
                "' is used before initialization.",
                id->location.line,
                id->location.column,
                id->name
            );
        }
        currentExprType = sym->dataType;
        return;
    }

    // 3. Unary expressions (-x, not x)
    if (UnaryExpr* unary = dynamic_cast<UnaryExpr*>(expression))
    {
        analyzeExpression(unary->operand);
        DataType opType = currentExprType;
        currentExprType = TYPE_EMPTY;

        if (isEmptyType(opType))
        {
            return;
        }

        if (unary->operation == OP_NEGATE && isNumericType(opType))
        {
            currentExprType = opType;
        }
        else if (unary->operation == OP_NOT && isTruthType(opType))
        {
            currentExprType = TYPE_VIBECHECK;
        }
        else
        {
            string operatorName =
                (unary->operation == OP_NEGATE) ? "-" : "not";

            reportSemanticError(
                ErrorCodes::M004,
                "Invalid operand type for unary operator '" +
                operatorName + "'.",
                unary->location.line,
                unary->location.column,
                operatorName
            );
        }
        return;
    }

    // 4. Binary expressions (arithmetic, relational, equality, logical)
    if (BinaryExpr* bin = dynamic_cast<BinaryExpr*>(expression))
    {
        analyzeExpression(bin->left);
        DataType left = currentExprType;

        analyzeExpression(bin->right);
        DataType right = currentExprType;

        currentExprType = TYPE_EMPTY;

        if (isEmptyType(left) || isEmptyType(right))
        {
            return;
        }

        BinaryOp op = bin->operation;

        // Arithmetic (+, -, *, /, %) -> same numeric type
        if (op == OP_ADD || op == OP_SUBTRACT || op == OP_MULTIPLY ||
            op == OP_DIVIDE || op == OP_MODULUS)
        {
            if (isNumericType(left) && left == right)
            {
                currentExprType = left;
            }
            else
            {
                string operatorName;

                switch (op)
                {
                    case OP_ADD:      operatorName = "+"; break;
                    case OP_SUBTRACT: operatorName = "-"; break;
                    case OP_MULTIPLY: operatorName = "*"; break;
                    case OP_DIVIDE:   operatorName = "/"; break;
                    case OP_MODULUS:  operatorName = "%"; break;
                    default:          operatorName = "arithmetic"; break;
                }

                reportSemanticError(
                    ErrorCodes::M004,
                    "Invalid operand types for arithmetic operator '" +
                    operatorName + "'.",
                    bin->location.line,
                    bin->location.column,
                    operatorName
                );
            }
        }
        // Relational (<, <=, >, >=) -> same numeric type, returns TYPE_VIBECHECK
        else if (op == OP_LESS || op == OP_LESS_EQUAL ||
                 op == OP_GREATER || op == OP_GREATER_EQUAL)
        {
            if (isNumericType(left) && left == right)
            {
                currentExprType = TYPE_VIBECHECK;
            }
            else
            {
                string operatorName;

                switch (op)
                {
                    case OP_LESS:          operatorName = "<"; break;
                    case OP_LESS_EQUAL:    operatorName = "<="; break;
                    case OP_GREATER:       operatorName = ">"; break;
                    case OP_GREATER_EQUAL: operatorName = ">="; break;
                    default:               operatorName = "relational"; break;
                }

                reportSemanticError(
                    ErrorCodes::M004,
                    "Invalid operand types for relational operator '" +
                    operatorName + "'.",
                    bin->location.line,
                    bin->location.column,
                    operatorName
                );
            }
        }
        // Equality (==, !=) -> matching types, returns TYPE_VIBECHECK
        else if (op == OP_EQUAL || op == OP_NOT_EQUAL)
        {
            if (left == right)
            {
                currentExprType = TYPE_VIBECHECK;
            }
            else
            {
                string operatorName =
                    (op == OP_EQUAL) ? "==" : "!=";

                reportSemanticError(
                    ErrorCodes::M004,
                    "Invalid operand types for equality operator '" +
                    operatorName + "'.",
                    bin->location.line,
                    bin->location.column,
                    operatorName
                );
            }
        }
        // Logical (and, or) -> truth types (VIBECHECK), returns TYPE_VIBECHECK
        else if (op == OP_AND || op == OP_OR)
        {
            if (isTruthType(left) && isTruthType(right))
            {
                currentExprType = TYPE_VIBECHECK;
            }
            else
            {
                string operatorName =
                    (op == OP_AND) ? "and" : "or";

                reportSemanticError(
                    ErrorCodes::M004,
                    "Invalid operand types for logical operator '" +
                    operatorName + "'.",
                    bin->location.line,
                    bin->location.column,
                    operatorName
                );
            }
        }
        return;
    }

    // 5. Function calls (traverse arguments)
    // 5. Function calls
    if (FunctionCallExpr* call =
        dynamic_cast<FunctionCallExpr*>(expression))
    {
        validateFunctionCall(call);

        // Check whether this is a declared EMPTY function.
        Symbol* functionSymbol = nullptr;

        LookupStatus status =
            symbolTable.lookupGlobal(
                call->functionName,
                functionSymbol
            );

        if (status == LOOKUP_FOUND &&
            functionSymbol != nullptr &&
            functionSymbol->kind == SYMBOL_FUNCTION &&
            functionSymbol->returnType == TYPE_EMPTY)
        {
            reportSemanticError(
                ErrorCodes::M013,
                "Empty function '" + string(call->functionName) +
                "' cannot be used as an expression.",
                call->location.line,
                call->location.column,
                call->functionName
            );

            currentExprType = TYPE_EMPTY;
        }

        return;
    }
   
}

// ==========================================
// ASSIGNMENT VALIDATION
// ==========================================

void SemanticAnalyzer::analyzeAssignment(AssignmentStmt* statement)
{
    if (statement == nullptr)
    {
        return;
    }

    Symbol* target = nullptr;
    LookupStatus status = symbolTable.lookup(statement->variableName, target);

    if (status == LOOKUP_NOT_FOUND)
    {
        reportSemanticError(
            ErrorCodes::M001,
            "Undeclared variable '" + string(statement->variableName) +
            "' used as an assignment target.",
            statement->location.line,
            statement->location.column,
            statement->variableName
        );
        return;
    }
    if (status == LOOKUP_INACCESSIBLE)
    {
        reportSemanticError(
            ErrorCodes::M007,
            "Variable '" + string(statement->variableName) +
            "' is outside its accessible scope.",
            statement->location.line,
            statement->location.column,
            statement->variableName
        );
        return;
    }
    if (!target->isMutable || target->kind == SYMBOL_CONSTANT)
    {
        reportSemanticError(
            ErrorCodes::M006,
            "Cannot assign a new value to constant or immutable identifier '" +
            string(statement->variableName) + "'.",
            statement->location.line,
            statement->location.column,
            statement->variableName
        );
        return;
    }

    analyzeExpression(statement->value);
    DataType rhsType = currentExprType;

    if (!isEmptyType(rhsType))
    {
        if (!areTypesCompatible(target->dataType, rhsType))
        {
            reportSemanticError(
                ErrorCodes::M003,
                "Cannot assign a value of an incompatible type to variable '" +
                string(statement->variableName) + "'.",
                statement->location.line,
                statement->location.column,
                statement->variableName
            );
            return;
        }

        symbolTable.markInitialized(statement->variableName);
    }
}


// =========================================
// 11. PRINT STATEMENT
// =========================================


void SemanticAnalyzer::analyzePrintStatement(
    PrintStmt* statement)
{
    if (statement == nullptr)
    {
        return;
    }

    // Validate the expression passed to spilltea.
    analyzeExpression(statement->expression);

    DataType outputType = currentExprType;

    if (isEmptyType(outputType))
    {
        return;
    }
    // Supported printable types:
    // WHOLE, DECIMAL, VIBECHECK, LETTER and TEXT.
    if (outputType != TYPE_WHOLE &&
        outputType != TYPE_DECIMAL &&
        outputType != TYPE_VIBECHECK &&
        outputType != TYPE_LETTER &&
        outputType != TYPE_TEXT)
    {
        cout << "Output error: Unsupported data type in "
             << "spilltea at line "
             << statement->location.line
             << ", column "
             << statement->location.column
             << ".\n";
    }
}


// =========================================
// 12. INPUT STATEMENT
// =========================================


void SemanticAnalyzer::analyzeInputStatement(
    InputStmt* statement)
{
    if (statement == nullptr)
    {
        return;
    }

    // Search for the input target in the symbol table.
    Symbol* target = nullptr;

    LookupStatus status =
        symbolTable.lookup(statement->variableName, target);

    // M001: Identifier was never declared.
    if (status == LOOKUP_NOT_FOUND)
    {
        reportSemanticError(
            ErrorCodes::M001,
            "Undeclared variable '" + string(statement->variableName) +
            "' used in lockin.",
            statement->location.line,
            statement->location.column,
            statement->variableName
        );

        return;
    }

    // M007: Identifier was declared in an inaccessible scope.
    if (status == LOOKUP_INACCESSIBLE)
    {
        reportSemanticError(
            ErrorCodes::M007,
            "Variable '" + string(statement->variableName) +
            "' is outside its accessible scope.",
            statement->location.line,
            statement->location.column,
            statement->variableName
        );

        return;
    }

    if (target == nullptr)
    {
        return;
    }

    // Constants cannot be input targets.
    if (target->kind == SYMBOL_CONSTANT ||
        !target->isMutable)
    {
        reportSemanticError(
            ErrorCodes::M006,
            "Cannot use lockin with constant or immutable identifier '" +
            string(statement->variableName) + "'.",
            statement->location.line,
            statement->location.column,
            statement->variableName
        );

        return;
    }

    // Only variables and parameters can receive input.
    if (target->kind != SYMBOL_VARIABLE &&
        target->kind != SYMBOL_PARAMETER)
    {
        cout << "Input error: Identifier '"
             << statement->variableName
             << "' is not a valid input variable at line "
             << statement->location.line
             << ", column "
             << statement->location.column
             << ".\n";

        return;
    }

    // A successful input operation initializes the variable.
    symbolTable.markInitialized(statement->variableName);
}


// =========================================
// 13. FUNCTION CALL STATEMENT
// =========================================

void SemanticAnalyzer::analyzeFunctionCallStatement(
    ExprStmt* statement)
{
    if (statement == nullptr ||
        statement->functionCall == nullptr)
    {
        return;
    }

    // A standalone function call may return either
    // a value or TYPE_EMPTY.
    validateFunctionCall(statement->functionCall);
}


// =========================================
// 14. RETURN STATEMENT
// =========================================

// ==========================================
// RETURN STATEMENT VALIDATION
// ==========================================

void SemanticAnalyzer::analyzeReturnStatement(
    ReturnStmt* statement)
{
    if (statement == nullptr)
    {
        return;
    }

    // Return statements are validated using the
    // return type of the currently analyzed function.
    if (!analyzingFunction)
    {
        return;
    }

    // CASE 1: EMPTY FUNCTION
    if (currentFunctionReturnType == TYPE_EMPTY)
    {
        // deliver; is valid in an EMPTY function.
        if (statement->returnValue == nullptr)
        {
            return;
        }

        // Evaluate the expression even though it is invalid.
        analyzeExpression(statement->returnValue);

        // M013: EMPTY function cannot return a value.
        reportSemanticError(
            ErrorCodes::M013,
            "EMPTY function cannot return a value.",
            statement->location.line,
            statement->location.column,
            "deliver"
        );

        return;
    }

    // CASE 2: NON-EMPTY FUNCTION
    if (statement->returnValue == nullptr)
    {
        // M012: Required return value is missing.
        reportSemanticError(
            ErrorCodes::M012,
            "Non-empty function requires a return value.",
            statement->location.line,
            statement->location.column,
            "deliver"
        );

        return;
    }

    // Evaluate the returned expression.
    analyzeExpression(statement->returnValue);

    DataType actualType = currentExprType;

    // M011: Return type mismatch.
    if (!isEmptyType(actualType) &&
        actualType != currentFunctionReturnType)
    {
        reportSemanticError(
            ErrorCodes::M011,
            "Return type does not match the function's declared return type.",
            statement->location.line,
            statement->location.column,
            "deliver"
        );
    }
}
// ==========================================
// RETURN COMPLETENESS VALIDATION
// ==========================================

bool SemanticAnalyzer::blockAlwaysReturns(
    BlockStmt* block)
{
    if (block == nullptr)
    {
        return false;
    }

    // A block guarantees a return if at least one
    // statement in its sequential execution guarantees it.
    for (int i = 0; i < block->statementCount; i++)
    {
        if (statementAlwaysReturns(block->statements[i]))
        {
            return true;
        }
    }

    return false;
}


bool SemanticAnalyzer::statementAlwaysReturns(
    Stmt* statement)
{
    if (statement == nullptr)
    {
        return false;
    }

    // A return statement ends the current execution path.
    if (dynamic_cast<ReturnStmt*>(statement) != nullptr)
    {
        return true;
    }

    // A nested block guarantees a return if it contains
    // a statement that guarantees a return.
    if (BlockStmt* block =
        dynamic_cast<BlockStmt*>(statement))
    {
        return blockAlwaysReturns(block);
    }

    // An IF statement guarantees a return only when:
    // 1. Its then block always returns.
    // 2. Its else/cooked block exists.
    // 3. Its else/cooked block also always returns.
    if (IfStmt* conditional =
        dynamic_cast<IfStmt*>(statement))
    {
        if (conditional->thenBlock != nullptr &&
            conditional->elseBlock != nullptr)
        {
            return
                blockAlwaysReturns(conditional->thenBlock) &&
                blockAlwaysReturns(conditional->elseBlock);
        }

        // No cooked block means the condition can be false
        // and execution can continue without returning.
        return false;
    }

    // Loops are not guaranteed to execute, so a return
    // inside a loop alone does not guarantee a function return.
    return false;
}
// =========================================
// 15. IF STATEMENT
// =========================================


void SemanticAnalyzer::analyzeIfStatement(IfStmt* statement)
{
    if (statement == nullptr)
    {
        return;
    }

    // =====================================
    // 1. VALIDATE THE CONDITION
    // =====================================

    analyzeExpression(statement->condition);

    // Store the resulting expression type.
    DataType conditionType = currentExprType;

    // Check whether the condition is a truth value.
    if (!isEmptyType(conditionType) &&
        !isTruthType(conditionType))
    {
        reportSemanticError(
            ErrorCodes::M005,
            "Conditional statement requires a truth condition.",
            statement->location.line,
            statement->location.column,
            "clockit"
        );
    }


    // =====================================
    // 2. ANALYZE THE THEN BLOCK
    // =====================================

    // The then block gets its own scope.
    analyzeBlock(statement->thenBlock, true);


    // =====================================
    // 3. ANALYZE THE OPTIONAL ELSE BLOCK
    // =====================================

    if (statement->elseBlock != nullptr)
    {
        // The else block gets a separate scope.
        analyzeBlock(statement->elseBlock, true);
    }
}




// =========================================
// 16. WHILE STATEMENT
// =========================================


void SemanticAnalyzer::analyzeWhileStatement(WhileStmt* statement)
{
    if (statement == nullptr)
    {
        return;
    }

    // 1. Evaluate the while-loop condition.
    analyzeExpression(statement->condition);

    DataType conditionType = currentExprType;

    // 2. Check whether the condition is a truth value.
    if (!isEmptyType(conditionType) &&
        !isTruthType(conditionType))
    {
        reportSemanticError(
            ErrorCodes::M005,
            "While loop condition must be a truth value.",
            statement->location.line,
            statement->location.column,
            "aurafarming"
        );
    }

    // 3. Enter the loop context.
    loopDepth++;

    // 4. Analyze the loop body in its own scope.
    analyzeBlock(statement->body, true);

    // 5. Exit the loop context.
    loopDepth--;
}


// =========================================
// 17. FOR STATEMENT
// =========================================

void SemanticAnalyzer::analyzeForStatement(ForStmt* statement)
{
    if (statement == nullptr)
    {
        return;
    }

    // 1. Evaluate the starting expression.
    analyzeExpression(statement->startExpression);

    DataType startType = currentExprType;

    // 2. Evaluate the ending expression.
    analyzeExpression(statement->endExpression);

    DataType endType = currentExprType;

    // 3. Validate the starting expression.
    if (!isEmptyType(startType) &&
        startType != TYPE_WHOLE)
    {
        reportSemanticError(
            ErrorCodes::M016,
            "Starting value of grindset must be TYPE_WHOLE.",
            statement->location.line,
            statement->location.column,
            "grindset"
        );
    }
    // 4. Validate the ending expression.
    if (!isEmptyType(endType) &&
        endType != TYPE_WHOLE)
    {
        reportSemanticError(
            ErrorCodes::M016,
            "Ending value of grindset must be TYPE_WHOLE.",
            statement->location.line,
            statement->location.column,
            "grindset"
        );
    }

    // 5. Create a separate loop scope.
    if (!symbolTable.enterScope())
    {
        cout << "Maximum scope limit reached.\n";
        return;
    }

    // 6. Check whether the loop variable is already
    //    declared in the current loop scope.
    if (symbolTable.isDeclaredInCurrentScope(
        statement->variableName))
    {
        reportSemanticError(
            ErrorCodes::M002,
            "Duplicate loop variable declaration '" +
            string(statement->variableName) + "'.",
            statement->location.line,
            statement->location.column,
            statement->variableName
        );
    }
    else if (!symbolTable.insertVariable(
        statement->variableName,
        TYPE_WHOLE,
        true,
        statement->location))
    {
        cout << "Loop error: Could not declare loop variable '"
            << statement->variableName << "'.\n";
    }


    // 7. Enter the active loop context.
    loopDepth++;

    // 8. Analyze the loop body in the loop scope.
    analyzeBlock(statement->body, false);

    // 9. Leave the active loop context.
    loopDepth--;

    // 10. Exit the loop scope.
    symbolTable.exitScope();
}

// =========================================
// 18. BREAK STATEMENT
// =========================================
void SemanticAnalyzer::analyzeBreakStatement(BreakStmt* statement)
{
    if (statement == nullptr)
    {
        return;
    }

    // dip is only valid inside a loop.
    if (loopDepth <= 0)
    {
        reportSemanticError(
            ErrorCodes::M014,
            "'dip' can only be used inside a loop.",
            statement->location.line,
            statement->location.column,
            "dip"
        );
    }
}
// =========================================
// 19. CONTINUE STATEMENT
// =========================================
void SemanticAnalyzer::analyzeContinueStatement(ContinueStmt* statement)
{
    if (statement == nullptr)
    {
        return;
    }

    // skip is only valid inside a loop.
    if (loopDepth <= 0)
    {
        reportSemanticError(
            ErrorCodes::M014,
            "'skip' can only be used inside a loop.",
            statement->location.line,
            statement->location.column,
            "skip"
        );
    }
}
// ==========================================
// SECTION 5: TYPE-CHECKING UTILITIES
// ==========================================

bool SemanticAnalyzer::isNumericType(DataType type)
{
    return type == TYPE_WHOLE || type == TYPE_DECIMAL;
}

bool SemanticAnalyzer::isTruthType(DataType type)
{
    return type == TYPE_VIBECHECK;
}

bool SemanticAnalyzer::isEmptyType(DataType type)
{
    return type == TYPE_EMPTY;
}

bool SemanticAnalyzer::areTypesCompatible(DataType expected, DataType actual)
{
    if (expected == TYPE_EMPTY || actual == TYPE_EMPTY)
    {
        return false;
    }
    return expected == actual;
}
