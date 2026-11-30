
#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "SymbolTabl.h"
#include "AST.h"
#include "token.h"

class SemanticAnalyzer
{
private:

    // Symbol Table
    SymbolTable symbolTable;
    DataType currentExprType;

    // Tracks how many loops are currently active.
    int loopDepth;

    // Main AST traversal functions
    void analyzeGlobalDeclarations(Program* program);
    void analyzeFunctions(Program* program);
    void analyzeMainBlock(Program* program);

    // Block and statement traversal
    void analyzeBlock(BlockStmt* block, bool createScope = true);
    void analyzeStatement(Stmt* statement);

      // Type utilities
    bool isNumericType(DataType type);
    bool isTruthType(DataType type);
    bool isEmptyType(DataType type);
    bool areTypesCompatible(DataType expected, DataType actual);

    // Declaration analysis
    void analyzeVariableDeclaration(VariableDecl* declaration);
    void analyzeConstantDeclaration(ConstantDecl* declaration);

    // Expression analysis
    void analyzeExpression(Expr* expression);

    // Control-flow analysis
    void analyzeIfStatement(IfStmt* statement);
    void analyzeWhileStatement(WhileStmt* statement);
    void analyzeForStatement(ForStmt* statement);
    void analyzeBreakStatement(BreakStmt* statement);
    void analyzeContinueStatement(ContinueStmt* statement);

    // Other statement analysis
    void analyzeAssignment(AssignmentStmt* statement);
    void analyzeInputStatement(InputStmt* statement);
    void analyzePrintStatement(PrintStmt* statement);
    void analyzeFunctionCallStatement(ExprStmt* statement);
    void analyzeReturnStatement(ReturnStmt* statement);

public:

    SemanticAnalyzer();

    // Main semantic analysis entry point
    void analyzeProgram(Program* program);

};

#endif
