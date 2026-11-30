
#ifndef PARSER_H
#define PARSER_H

#include <string>
#include "../lexer/token.h"
#include "../ast/ast.h"
#include "../errors/error_handler.h"

using namespace std;

// Maximum number of syntax errors stored by the parser.
const int MAX_PARSE_ERRORS = 100;

// Stores information about an individual syntax error.
struct ParseError
{
    string message;
    int line;
    int column;
};

class Parser
{
private:
    ErrorHandler& errorHandler;
    // Token array received from the lexer
    Token* tokens;

    // Total number of tokens
    int tokenCount;

    // Current position in the token array
    int currentIndex;

    // Local syntax error storage.
    ParseError errors[MAX_PARSE_ERRORS];

    int errorCount;

    // Safe EOF token if token access goes out of bounds
    Token eofToken;
    // Expression parsing helpers
    Expr* parseLogicalOr();
    Expr* parseLogicalAnd();
    Expr* parseNotExpression();
    Expr* parseEquality();
    Expr* parseComparison();
    Expr* parseTerm();
    Expr* parseFactor();
    Expr* parseUnary();
    Expr* parsePrimary();

     // Other parsing helpers
    DataType parseDataType();
    FunctionCallExpr* parseFunctionCall(Token name);
    bool addArgumentToCall(FunctionCallExpr* call);
    void copyName(char* destination, const string& source);
    void synchronize();

    // Individual statement parsers
    Stmt* parseVariableDeclaration();
    Stmt* parseConstantDeclaration();
    Stmt* parseAssignment();
    Stmt* parsePrintStatement();
    Stmt* parseInputStatement();
    Stmt* parseFunctionCallStatement();
    Stmt* parseReturnStatement();

    // Control statement parsers
    Stmt* parseIfStatement();
    Stmt* parseWhileStatement();
    Stmt* parseForStatement();
    Stmt* parseBreakStatement();
    Stmt* parseContinueStatement();

    // Parameter and function declaration helpers
    void parseParameter(FunctionDecl* func);
    void parseParameterList(FunctionDecl* func);
    FunctionDecl* parseFunctionDeclaration();

public:

    // Constructor
    Parser(Token* tokenArray, int count, ErrorHandler& handler);

    // =================================
    // TOKEN NAVIGATION FUNCTIONS
    // =================================

    // Returns the current token
    Token current();

    // Looks ahead without consuming
    Token peek(int offset = 1);

    // Moves to the next token
    Token advance();

    // Checks current token type
    bool check(TokenType type);

    // Checks current keyword
    bool checkKeyword(string keyword);

    // Checks and consumes a matching token
    bool match(TokenType type);

    // Checks and consumes a matching keyword
    bool matchKeyword(string keyword);

    // Requires a specific token
    Token consume(TokenType type, string message);

    // Requires a specific keyword
    Token consumeKeyword(string keyword, string message);

    // Checks whether EOF has been reached
    bool isAtEnd();

    // =================================
    // ERROR HANDLING
    // =================================

    void reportError(string message, string code = "S005");

    bool hadError();

    int getErrorCount();



    void printErrors();


    // Main parsing entry points
    Stmt* parseStatement();
    BlockStmt* parseBlock();
    Expr* parseExpression();

    // Program and main block entry points
    BlockStmt* parseMainBlock();
    Program* parseProgram();
};

#endif
#pragma once
