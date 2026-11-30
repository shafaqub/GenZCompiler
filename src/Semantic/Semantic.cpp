
#include "Semantic.h"
#include <iostream>

using namespace std;


// =========================================
// 1. CONSTRUCTOR
// =========================================

SemanticAnalyzer::SemanticAnalyzer()
{
    currentExprType = TYPE_EMPTY;
}


// =========================================
// 2. MAIN ENTRY POINT
// =========================================


void SemanticAnalyzer::analyzeProgram(Program* program)
{
    if (program == nullptr)
    {
        cout << "Cannot analyze a null program.\n";
        return;
    }

    // Insert program name into global scope.
    symbolTable.insertProgram(program);

    // Analyze global declarations.
    analyzeGlobalDeclarations(program);

    // Analyze function declarations and bodies.
    analyzeFunctions(program);

    // Analyze main block.
    analyzeMainBlock(program);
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

    for (int i = 0; i < program->functionCount; i++)
    {
        FunctionDecl* function = program->functions[i];

        if (function == nullptr)
        {
            continue;
        }

        // Create a separate function scope.
        if (!symbolTable.enterScope())
        {
            cout << "Maximum scope limit reached.\n";
            return;
        }

        // Insert function parameters.
        for (int j = 0; j < function->parameterCount; j++)
        {
            Parameter& parameter = function->parameters[j];

           if (!symbolTable.isDeclaredInCurrentScope(parameter.name))
            {
                symbolTable.insertParameter(
                    parameter.name,
                    parameter.dataType,
                    function->location
                );
        }
    }
        // Analyze the function body without
        // creating another scope.
        analyzeBlock(function->body, false);

        // Leave function scope.
        symbolTable.exitScope();
    }
}



// =========================================
// 5. MAIN BLOCK
// =========================================


void SemanticAnalyzer::analyzeMainBlock(Program* program)
{
    if (program == nullptr || program->mainBlock == nullptr)
    {
        return;
    }

    // Create main scope.
    if (!symbolTable.enterScope())
    {
        cout << "Maximum scope limit reached.\n";
        return;
    }

    // Main block already has its own scope.
    analyzeBlock(program->mainBlock, false);

    // Leave main scope.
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

    else if (BlockStmt* node =
        dynamic_cast<BlockStmt*>(statement))
    {
        analyzeBlock(node);
    }

    // BreakStmt and ContinueStmt will be
    // handled during control-flow validation.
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
        //error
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
                //error add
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
        // error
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
                // error
            }
            else
            {
                initialized = true;
            }
        }
    }
    else
    {
        //error
    }

    symbolTable.insertConstant(
        declaration->name,
        declaration->dataType,
        initialized,
        declaration->location
    );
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

        if (status == LOOKUP_NOT_FOUND || status == LOOKUP_INACCESSIBLE)
        {
            // Error M001 / M007
            return;
        }
        if (!sym->initialized)
        {
            // Error M015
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
            // Error M004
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
                // Error M004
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
                // Error M004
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
                // Error M004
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
                // Error M004
            }
        }
        return;
    }

    // 5. Function calls (traverse arguments)
   // 5. Function calls (traverse arguments + get return type)
    if (FunctionCallExpr* call = dynamic_cast<FunctionCallExpr*>(expression))
    {
        for (int i = 0; i < call->argumentCount; i++)
        {
            analyzeExpression(call->arguments[i]);
        }

        Symbol* fnSym = nullptr;
        LookupStatus fnStatus = symbolTable.lookup(call->functionName, fnSym);

        if (fnStatus == LOOKUP_FOUND && fnSym != nullptr)
        {
            currentExprType = fnSym->returnType;
        }
        else
        {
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
        // error
        return;
    }
    if (status == LOOKUP_INACCESSIBLE)
    {
        // error
        return;
    }
    if (!target->isMutable || target->kind == SYMBOL_CONSTANT)
    {
        // error
        return;
    }

    analyzeExpression(statement->value);
    DataType rhsType = currentExprType;

    if (!isEmptyType(rhsType))
    {
        if (!areTypesCompatible(target->dataType, rhsType))
        {
            //error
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
    if (statement == 0)
        return;

    analyzeExpression(statement->expression);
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

    Symbol* target = nullptr;
    LookupStatus status = symbolTable.lookup(statement->variableName, target);

    if (status == LOOKUP_FOUND && target != nullptr && target->isMutable)
    {
        symbolTable.markInitialized(statement->variableName);
    }
}


// =========================================
// 13. FUNCTION CALL STATEMENT
// =========================================

void SemanticAnalyzer::analyzeFunctionCallStatement(
    ExprStmt* statement)
{
    if (statement == 0)
        return;

    analyzeExpression(statement->functionCall);
}


// =========================================
// 14. RETURN STATEMENT
// =========================================

void SemanticAnalyzer::analyzeReturnStatement(
    ReturnStmt* statement)
{
    if (statement == 0)
        return;

    analyzeExpression(statement->returnValue);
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
        cout << "M005: Conditional statement "
             << "requires a truth condition at line "
             << statement->location.line
             << ", column "
             << statement->location.column
             << ".\n";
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

    analyzeExpression(statement->condition);

    // While body gets its own scope.
    analyzeBlock(statement->body, true);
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

    // Evaluate the starting and ending expressions
    // in the enclosing scope.
    analyzeExpression(statement->startExpression);
    analyzeExpression(statement->endExpression);

    // Create loop scope.
    if (!symbolTable.enterScope())
    {
        cout << "Maximum scope limit reached.\n";
        return;
    }

    // Insert loop variable as an initialized whole.
    symbolTable.insertVariable(
        statement->variableName,
        TYPE_WHOLE,
        true,
        statement->location
    );

    // Analyze body in the loop scope.
    analyzeBlock(statement->body, false);

    // Leave loop scope.
    symbolTable.exitScope();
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
