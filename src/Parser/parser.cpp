
#include "parser.h"
#include <iostream>
#include <cstring>
#include <cstdlib>

using namespace std;


// =========================================
// 1. CONSTRUCTOR
// =========================================

Parser::Parser(Token* tokenArray, int count, ErrorHandler& handler)
    : errorHandler(handler)
{
    tokens = tokenArray;
    tokenCount = count;

    currentIndex = 0;
    errorCount = 0;

    // Initialize fallback EOF token
    eofToken.type = TokenType::END_OF_FILE;
    eofToken.lexeme = "$";
    eofToken.line = 0;
    eofToken.column = 0;
}


// =========================================
// 2. CURRENT TOKEN
// =========================================

Token Parser::current()
{
    if (tokens == 0 || tokenCount <= 0)
    {
        return eofToken;
    }

    if (currentIndex >= tokenCount)
    {
        return eofToken;
    }

    return tokens[currentIndex];
}


// =========================================
// 3. LOOKAHEAD / PEEK
// =========================================

Token Parser::peek(int offset)
{
    if (tokens == 0 || tokenCount <= 0)
    {
        return eofToken;
    }

    int nextIndex = currentIndex + offset;

    if (nextIndex < 0 || nextIndex >= tokenCount)
    {
        return eofToken;
    }

    return tokens[nextIndex];
}


// =========================================
// 4. ADVANCE
// =========================================

Token Parser::advance()
{
    Token previous = current();

    // Never move beyond EOF
    if (!isAtEnd())
    {
        currentIndex++;
    }

    return previous;
}


// =========================================
// 5. CHECK TOKEN TYPE
// =========================================

bool Parser::check(TokenType type)
{
    if (isAtEnd())
    {
        return type == TokenType::END_OF_FILE;
    }

    return current().type == type;
}


// =========================================
// 6. CHECK KEYWORD
// =========================================

bool Parser::checkKeyword(string keyword)
{
    Token tok = current();

    return tok.type == TokenType::KEYWORD &&
        tok.lexeme == keyword;
}


// =========================================
// 7. MATCH TOKEN
// =========================================

bool Parser::match(TokenType type)
{
    if (check(type))
    {
        advance();
        return true;
    }

    return false;
}


// =========================================
// 8. MATCH KEYWORD
// =========================================

bool Parser::matchKeyword(string keyword)
{
    if (checkKeyword(keyword))
    {
        advance();
        return true;
    }

    return false;
}


// =========================================
// 9. CONSUME REQUIRED TOKEN
// =========================================

Token Parser::consume(TokenType type, string message)
{
    if (check(type))
    {
        return advance();
    }

    reportError(message);

    return current();
}


// =========================================
// 10. CONSUME REQUIRED KEYWORD
// =========================================

Token Parser::consumeKeyword(string keyword, string message)
{
    if (checkKeyword(keyword))
    {
        return advance();
    }

    reportError(message);

    return current();
}


// =========================================
// 11. CHECK END OF FILE
// =========================================

bool Parser::isAtEnd()
{
    if (tokens == 0 || tokenCount <= 0)
    {
        return true;
    }

    return currentIndex >= tokenCount ||
        tokens[currentIndex].type == TokenType::END_OF_FILE;
}


// =========================================
// 12. REPORT SYNTAX ERROR
// =========================================

void Parser::reportError(string message, string code)
{
    if (errorCount >= MAX_PARSE_ERRORS)
    {
        return;
    }

    Token tok = current();

    // Store the syntax error locally.
    errors[errorCount].message = message;
    errors[errorCount].line = tok.line;
    errors[errorCount].column = tok.column;

    errorCount++;

    // Also store it in the shared compiler error handler.
    errorHandler.addDiagnostic(
        code,
        "syntax",
        message,
        tok.line,
        tok.column,
        tok.lexeme
    );
}

// =========================================
// 13. CHECK WHETHER ERRORS EXIST
// =========================================

bool Parser::hadError()
{
    return errorCount > 0;
}


// =========================================
// 14. GET ERROR COUNT
// =========================================

int Parser::getErrorCount()
{
    return errorCount;
}


// =========================================
// 15. DISPLAY SYNTAX ERRORS
// =========================================

void Parser::printErrors()
{
    if (errorCount == 0)
    {
        cout << "\nNo syntax errors found.\n";
        return;
    }

    cout << "\n========== SYNTAX ERRORS ==========\n";

    for (int i = 0; i < errorCount; i++)
    {
        cout << "Error " << i + 1 << ": "
            << errors[i].message
            << " at line "
            << errors[i].line
            << ", column "
            << errors[i].column
            << endl;
    }

    cout << "===================================\n";
}

// =========================================
// HELPER FUNCTIONS
// =========================================

void Parser::copyName(char* destination, const string& source)
{
    strncpy(destination, source.c_str(), MAX_NAME_LENGTH - 1);
    destination[MAX_NAME_LENGTH - 1] = '\0';
}


// =========================================
// DATA TYPE PARSER
// =========================================

DataType Parser::parseDataType()
{
    if (matchKeyword("whole"))
        return TYPE_WHOLE;

    if (matchKeyword("decimal"))
        return TYPE_DECIMAL;

    if (matchKeyword("vibecheck"))
        return TYPE_VIBECHECK;

    if (matchKeyword("letter"))
        return TYPE_LETTER;

    if (matchKeyword("text"))
        return TYPE_TEXT;

    if (matchKeyword("empty"))
        return TYPE_EMPTY;

    reportError("Expected a valid data type");

    return TYPE_WHOLE;
}


// =========================================
// EXPRESSION ENTRY POINT
// =========================================

Expr* Parser::parseExpression()
{
    return parseLogicalOr();
}

// =========================================
// LOGICAL OR - LOWEST PRECEDENCE
// =========================================

Expr* Parser::parseLogicalOr()
{
    Expr* expression = parseLogicalAnd();

    while (check(TokenType::LOGICAL_OPERATOR) &&
           current().lexeme == "or")
    {
        advance();

        Expr* right = parseLogicalAnd();

        BinaryExpr* node = new BinaryExpr();

        node->left = expression;
        node->right = right;
        node->operation = OP_OR;

        expression = node;
    }

    return expression;
}


// =========================================
// LOGICAL AND
// =========================================

Expr* Parser::parseLogicalAnd()
{
    Expr* expression = parseNotExpression();

    while (check(TokenType::LOGICAL_OPERATOR) &&
           current().lexeme == "and")
    {
        advance();

        Expr* right = parseNotExpression();

        BinaryExpr* node = new BinaryExpr();

        node->left = expression;
        node->right = right;
        node->operation = OP_AND;

        expression = node;
    }

    return expression;
}
// =========================================
// NOT OPERATORS - RIGHT ASSOCIATIVE
// =========================================
Expr* Parser::parseNotExpression()
{
    if (check(TokenType::LOGICAL_OPERATOR) &&
        current().lexeme == "not")
    {
        advance();

        UnaryExpr* node = new UnaryExpr();

        node->operation = OP_NOT;
        node->operand = parseNotExpression();

        return node;
    }

    return parseEquality();
}
// =========================================
// EQUALITY OPERATORS
// =========================================
Expr* Parser::parseEquality()
{
    Expr* expression = parseComparison();

    while (check(TokenType::EQUALITY_OPERATOR))
    {
        Token op = advance();

        Expr* right = parseComparison();

        BinaryExpr* node = new BinaryExpr();

        node->left = expression;
        node->right = right;

        if (op.lexeme == "==")
            node->operation = OP_EQUAL;
        else
            node->operation = OP_NOT_EQUAL;

        expression = node;
    }

    return expression;
}


// =========================================
// RELATIONAL OPERATORS
// =========================================

Expr* Parser::parseComparison()
{
    Expr* expression = parseTerm();

    while (check(TokenType::RELATIONAL_OPERATOR))
    {
        Token op = advance();

        Expr* right = parseTerm();

        BinaryExpr* node = new BinaryExpr();

        node->left = expression;
        node->right = right;

        if (op.lexeme == "<")
            node->operation = OP_LESS;

        else if (op.lexeme == "<=")
            node->operation = OP_LESS_EQUAL;

        else if (op.lexeme == ">")
            node->operation = OP_GREATER;

        else if (op.lexeme == ">=")
            node->operation = OP_GREATER_EQUAL;

        expression = node;
    }

    return expression;
}


// =========================================
// ADDITION AND SUBTRACTION
// =========================================

Expr* Parser::parseTerm()
{
    Expr* expression = parseFactor();

    while (check(TokenType::ARITHMETIC_OPERATOR) &&
           (current().lexeme == "+" ||
            current().lexeme == "-"))
    {
        Token op = advance();

        Expr* right = parseFactor();

        BinaryExpr* node = new BinaryExpr();

        node->left = expression;
        node->right = right;

        if (op.lexeme == "+")
            node->operation = OP_ADD;
        else
            node->operation = OP_SUBTRACT;

        expression = node;
    }

    return expression;
}

// =========================================
// MULTIPLICATION, DIVISION, MODULUS
// =========================================

Expr* Parser::parseFactor()
{
    Expr* expression = parseUnary();

    while (check(TokenType::ARITHMETIC_OPERATOR) &&
           (current().lexeme == "*" ||
            current().lexeme == "/" ||
            current().lexeme == "%"))
    {
        Token op = advance();

        Expr* right = parseUnary();

        BinaryExpr* node = new BinaryExpr();

        node->left = expression;
        node->right = right;

        if (op.lexeme == "*")
            node->operation = OP_MULTIPLY;

        else if (op.lexeme == "/")
            node->operation = OP_DIVIDE;

        else
            node->operation = OP_MODULUS;

        expression = node;
    }

    return expression;
}

// =========================================
// UNARY OPERATORS - HIGHEST PRECENDENCE
// =========================================

Expr* Parser::parseUnary()
{
    if (check(TokenType::ARITHMETIC_OPERATOR) &&
        current().lexeme == "-")
    {
        advance();

        UnaryExpr* node = new UnaryExpr();

        node->operation = OP_NEGATE;
        node->operand = parseUnary();

        return node;
    }

    return parsePrimary();
}


// =========================================
// PRIMARY EXPRESSIONS
// =========================================

Expr* Parser::parsePrimary()
{
    Token tok = current();

    // Whole number
    if (match(TokenType::WHOLE_LITERAL))
    {
        LiteralExpr* node = new LiteralExpr();

        node->literalType = LITERAL_WHOLE;
        node->wholeValue = atoll(tok.lexeme.c_str());

        node->location = SourceLocation(tok.line, tok.column);

        return node;
    }

    // Decimal number
    if (match(TokenType::DECIMAL_LITERAL))
    {
        LiteralExpr* node = new LiteralExpr();

        node->literalType = LITERAL_DECIMAL;
        node->decimalValue = atof(tok.lexeme.c_str());

        node->location = SourceLocation(tok.line, tok.column);

        return node;
    }

    // Boolean
    if (match(TokenType::BOOLEAN_LITERAL))
    {
        LiteralExpr* node = new LiteralExpr();

        node->literalType = LITERAL_VIBECHECK;
        node->vibecheckValue = (tok.lexeme == "true");

        node->location = SourceLocation(tok.line, tok.column);

        return node;
    }

    // String
    if (match(TokenType::STRING_LITERAL))
    {
        LiteralExpr* node = new LiteralExpr();

        node->literalType = LITERAL_TEXT;

        string value = tok.lexeme;

        if (value.length() >= 2)
            value = value.substr(1, value.length() - 2);

        strncpy(node->textValue, value.c_str(),
                MAX_TEXT_LENGTH - 1);

        node->textValue[MAX_TEXT_LENGTH - 1] = '\0';

        node->location = SourceLocation(tok.line, tok.column);

        return node;
    }

    // Character
    if (match(TokenType::CHARACTER_LITERAL))
    {
        LiteralExpr* node = new LiteralExpr();

        node->literalType = LITERAL_LETTER;

        string value = tok.lexeme;

        if (value.length() >= 3)
            node->letterValue = value[1];

        node->location = SourceLocation(tok.line, tok.column);

        return node;
    }

    // Parenthesized expression
    if (match(TokenType::LPAREN))
    {
        Expr* expression = parseExpression();

        consume(TokenType::RPAREN,
                "Expected ')' after expression");

        return expression;
    }

    // Function call expression with heroera prefix
    if (matchKeyword("heroera"))
{
    Token name = consume(TokenType::IDENTIFIER,
                         "Expected function name");

    consume(TokenType::LPAREN,
            "Expected '(' after function name");

    return parseFunctionCall(name);
}

    // Identifier or function call
    if (match(TokenType::IDENTIFIER))
    {
        if (match(TokenType::LPAREN))
        {
            return parseFunctionCall(tok);
        }

        IdentifierExpr* node = new IdentifierExpr();

        copyName(node->name, tok.lexeme);

        node->location = SourceLocation(tok.line, tok.column);

        return node;
    }

    reportError("Expected an expression");

    // Advance to avoid getting stuck on an invalid token.
    if (!isAtEnd())
        advance();

    return 0;
}


// =========================================
// FUNCTION CALL ARGUMENTS
// =========================================

FunctionCallExpr* Parser::parseFunctionCall(Token name)
{
    FunctionCallExpr* node = new FunctionCallExpr();

    copyName(node->functionName, name.lexeme);

    node->location = SourceLocation(name.line, name.column);

    if (!check(TokenType::RPAREN))
    {
        addArgumentToCall(node);

        while (match(TokenType::COMMA))
        {
            addArgumentToCall(node);
        }
    }

    consume(TokenType::RPAREN,
            "Expected ')' after function arguments");

    return node;
}


bool Parser::addArgumentToCall(FunctionCallExpr* call)
{
    Expr* argument = parseExpression();

    if (argument == 0)
        return false;

    if (!call->addArgument(argument))
    {
        reportError("Too many function arguments");
        delete argument;
        return false;
    }

    return true;
}

// =========================================
// VARIABLE DECLARATION
// Grammar: sus name: type := expression;
// =========================================

Stmt* Parser::parseVariableDeclaration()
{
    Token start = consumeKeyword("sus", "Expected 'sus'");

    Token name = consume(TokenType::IDENTIFIER,
                         "Expected variable name");

    consume(TokenType::COLON,
            "Expected ':' after variable name");

    DataType type = parseDataType();

    consume(TokenType::INITIALIZATION_OPERATOR,
            "Expected ':=' in variable declaration");

    Expr* initializer = parseExpression();

    consume(TokenType::SEMICOLON,
            "Expected ';' after variable declaration");

    VariableDecl* node = new VariableDecl();

    copyName(node->name, name.lexeme);
    node->dataType = type;
    node->initializer = initializer;

    node->location = SourceLocation(start.line, start.column);

    return node;
}


// =========================================
// CONSTANT DECLARATION
// Grammar: lock name: type := expression;
// =========================================

Stmt* Parser::parseConstantDeclaration()
{
    Token start = consumeKeyword("lock", "Expected 'lock'");

    Token name = consume(TokenType::IDENTIFIER,
                         "Expected constant name");

    consume(TokenType::COLON,
            "Expected ':' after constant name");

    DataType type = parseDataType();

    consume(TokenType::INITIALIZATION_OPERATOR,
            "Expected ':=' in constant declaration");

    Expr* initializer = parseExpression();

    consume(TokenType::SEMICOLON,
            "Expected ';' after constant declaration");

    ConstantDecl* node = new ConstantDecl();

    copyName(node->name, name.lexeme);
    node->dataType = type;
    node->initializer = initializer;

    node->location = SourceLocation(start.line, start.column);

    return node;
}


// =========================================
// ASSIGNMENT STATEMENT
// Grammar: Identifier = Expression;
// =========================================

Stmt* Parser::parseAssignment()
{
    Token name = consume(TokenType::IDENTIFIER,
                         "Expected variable name");

    consume(TokenType::ASSIGNMENT_OPERATOR,
            "Expected assignment operator '='");

    Expr* value = parseExpression();

    consume(TokenType::SEMICOLON,
            "Expected ';' after assignment");

    AssignmentStmt* node = new AssignmentStmt();

    copyName(node->variableName, name.lexeme);
    node->value = value;

    node->location = SourceLocation(name.line, name.column);

    return node;
}


// =========================================
// PRINT STATEMENT
// Grammar: spilltea(Expression);
// =========================================

Stmt* Parser::parsePrintStatement()
{
    Token start = consumeKeyword("spilltea",
                                 "Expected 'spilltea'");

    consume(TokenType::LPAREN,
            "Expected '(' after spilltea");

    Expr* expression = parseExpression();

    consume(TokenType::RPAREN,
            "Expected ')' after expression");

    consume(TokenType::SEMICOLON,
            "Expected ';' after print statement");

    PrintStmt* node = new PrintStmt();

    node->expression = expression;

    node->location = SourceLocation(start.line, start.column);

    return node;
}


// =========================================
// INPUT STATEMENT
// Grammar: lockin(Identifier);
// =========================================

Stmt* Parser::parseInputStatement()
{
    Token start = consumeKeyword("lockin",
                                 "Expected 'lockin'");

    consume(TokenType::LPAREN,
            "Expected '(' after lockin");

    Token name = consume(TokenType::IDENTIFIER,
                          "Expected variable name inside lockin");

    consume(TokenType::RPAREN,
            "Expected ')' after variable name");

    consume(TokenType::SEMICOLON,
            "Expected ';' after input statement");

    InputStmt* node = new InputStmt();

    copyName(node->variableName, name.lexeme);

    node->location = SourceLocation(start.line, start.column);

    return node;
}


// =========================================
// FUNCTION CALL STATEMENT
// Grammar: heroera name(arguments);
// =========================================

Stmt* Parser::parseFunctionCallStatement()
{
    Token start = consumeKeyword("heroera",
                                 "Expected 'heroera'");

    Token name = consume(TokenType::IDENTIFIER,
                         "Expected function name");

    consume(TokenType::LPAREN,
            "Expected '(' after function name");

    FunctionCallExpr* call = parseFunctionCall(name);

    consume(TokenType::SEMICOLON,
            "Expected ';' after function call");

    ExprStmt* node = new ExprStmt();

    node->functionCall = call;

    node->location = SourceLocation(start.line, start.column);

    return node;
}


// =========================================
// RETURN STATEMENT
// Grammar: deliver [Expression];
// =========================================

Stmt* Parser::parseReturnStatement()
{
    Token start = consumeKeyword("deliver",
                                 "Expected 'deliver'");

    Expr* value = 0;

    if (!check(TokenType::SEMICOLON))
    {
        value = parseExpression();
    }

    consume(TokenType::SEMICOLON,
            "Expected ';' after return statement");

    ReturnStmt* node = new ReturnStmt();

    node->returnValue = value;

    node->location = SourceLocation(start.line, start.column);

    return node;
}


// =========================================
// STATEMENT DISPATCHER
// =========================================

Stmt* Parser::parseStatement()
{
    if (checkKeyword("sus"))
        return parseVariableDeclaration();

    if (checkKeyword("lock"))
        return parseConstantDeclaration();

    if (checkKeyword("spilltea"))
        return parsePrintStatement();

    if (checkKeyword("lockin"))
        return parseInputStatement();

    if (checkKeyword("clockit"))
        return parseIfStatement();

    if (checkKeyword("aurafarming"))
        return parseWhileStatement();

    if (checkKeyword("grindset"))
        return parseForStatement();

    if (checkKeyword("heroera"))
        return parseFunctionCallStatement();

    if (checkKeyword("deliver"))
        return parseReturnStatement();

    if (checkKeyword("dip"))
        return parseBreakStatement();

    if (checkKeyword("skip"))
        return parseContinueStatement();

    if (check(TokenType::LBRACE))
        return parseBlock();

    // Identifier followed by '=' means assignment.
    if (check(TokenType::IDENTIFIER))
    {
        if (peek().type == TokenType::ASSIGNMENT_OPERATOR)
            return parseAssignment();
    }

    reportError("Invalid statement");

    synchronize();

    return 0;
}


// =========================================
// ERROR RECOVERY
// =========================================

void Parser::synchronize()
{
    if (!isAtEnd())
        advance();

    while (!isAtEnd())
    {
        if (current().type == TokenType::SEMICOLON)
        {
            advance();
            return;
        }

        if (current().type == TokenType::RBRACE)
            return;

        if (checkKeyword("sus") ||
            checkKeyword("lock") ||
            checkKeyword("spilltea") ||
            checkKeyword("lockin") ||
            checkKeyword("clockit") ||
            checkKeyword("aurafarming") ||
            checkKeyword("grindset") ||
            checkKeyword("heroera") ||
            checkKeyword("deliver") ||
            checkKeyword("dip") ||
            checkKeyword("skip"))
        {
            return;
        }

        advance();
    }
}


// =========================================
// BLOCK PARSER
// Grammar: { Statement* }
// =========================================

BlockStmt* Parser::parseBlock()
{
    Token start = consume(TokenType::LBRACE,
                          "Expected '{' to start block");

    BlockStmt* node = new BlockStmt();

    node->location = SourceLocation(start.line, start.column);

    while (!check(TokenType::RBRACE) && !isAtEnd())
    {
        int previousIndex = currentIndex;

        Stmt* statement = parseStatement();

        if (statement != 0)
        {
            if (!node->addStatement(statement))
            {
                reportError("Maximum statements in block exceeded");
                delete statement;
            }
        }

        // Safety: prevent infinite loops.
        if (currentIndex == previousIndex)
        {
            if (!isAtEnd())
                advance();
        }
    }

    consume(TokenType::RBRACE,
            "Expected '}' after block");

    return node;
}

// =========================================
// IF STATEMENT
// Grammar:
// clockit (Expression) Block [cooked Block]
// =========================================

Stmt* Parser::parseIfStatement()
{
    Token start = consumeKeyword("clockit",
                                 "Expected 'clockit'");

    consume(TokenType::LPAREN,
            "Expected '(' after clockit");

    Expr* condition = parseExpression();

    consume(TokenType::RPAREN,
            "Expected ')' after condition");

    BlockStmt* thenBlock = parseBlock();

    BlockStmt* elseBlock = 0;

    if (matchKeyword("cooked"))
    {
        elseBlock = parseBlock();
    }

    IfStmt* node = new IfStmt();

    node->condition = condition;
    node->thenBlock = thenBlock;
    node->elseBlock = elseBlock;

    node->location = SourceLocation(start.line, start.column);

    return node;
}


// =========================================
// WHILE STATEMENT
// Grammar:
// aurafarming (Expression) Block
// =========================================

Stmt* Parser::parseWhileStatement()
{
    Token start = consumeKeyword("aurafarming",
                                 "Expected 'aurafarming'");

    consume(TokenType::LPAREN,
            "Expected '(' after aurafarming");

    Expr* condition = parseExpression();

    consume(TokenType::RPAREN,
            "Expected ')' after while condition");

    BlockStmt* body = parseBlock();

    WhileStmt* node = new WhileStmt();

    node->condition = condition;
    node->body = body;

    node->location = SourceLocation(start.line, start.column);

    return node;
}


// =========================================
// FOR STATEMENT
// Grammar:
// grindset (Identifier from Expression
//           to Expression) Block
// =========================================

Stmt* Parser::parseForStatement()
{
    Token start = consumeKeyword("grindset",
                                 "Expected 'grindset'");

    consume(TokenType::LPAREN,
            "Expected '(' after grindset");

    Token variable = consume(TokenType::IDENTIFIER,
                             "Expected loop variable");

    consumeKeyword("from",
                   "Expected 'from' after loop variable");

    Expr* startValue = parseExpression();

    consumeKeyword("to",
                   "Expected 'to' after starting expression");

    Expr* endValue = parseExpression();

    consume(TokenType::RPAREN,
            "Expected ')' after loop bounds");

    BlockStmt* body = parseBlock();

    ForStmt* node = new ForStmt();

    copyName(node->variableName, variable.lexeme);

    node->startExpression = startValue;
    node->endExpression = endValue;
    node->body = body;

    node->location = SourceLocation(start.line, start.column);

    return node;
}


// =========================================
// BREAK STATEMENT
// Grammar: dip;
// =========================================

Stmt* Parser::parseBreakStatement()
{
    Token start = consumeKeyword("dip",
                                 "Expected 'dip'");

    consume(TokenType::SEMICOLON,
            "Expected ';' after dip");

    BreakStmt* node = new BreakStmt();

    node->location = SourceLocation(start.line, start.column);

    return node;
}


// =========================================
// CONTINUE STATEMENT
// Grammar: skip;
// =========================================

Stmt* Parser::parseContinueStatement()
{
    Token start = consumeKeyword("skip",
                                 "Expected 'skip'");

    consume(TokenType::SEMICOLON,
            "Expected ';' after skip");

    ContinueStmt* node = new ContinueStmt();

    node->location = SourceLocation(start.line, start.column);

    return node;
}

// =========================================
// 1. PARAMETER LIST (Task 3)
// =========================================

void Parser::parseParameter(FunctionDecl* func)
{
    DataType t = parseDataType();
    Token name = consume(TokenType::IDENTIFIER, "Expected parameter name");
    func->addParameter(name.lexeme.c_str(), t);
}

void Parser::parseParameterList(FunctionDecl* func)
{
    parseParameter(func);

    while (match(TokenType::COMMA))
    {
        parseParameter(func);
    }
}


// =========================================
// 2. FUNCTION DECLARATION (Task 4)
// =========================================

FunctionDecl* Parser::parseFunctionDeclaration()
{
    Token kw = consumeKeyword("sidequests", "Expected 'sidequests'");
    Token name = consume(TokenType::IDENTIFIER, "Expected function name");
    consume(TokenType::LPAREN, "Expected '('");

    FunctionDecl* func = new FunctionDecl();
    func->location = SourceLocation(kw.line, kw.column);
    copyName(func->functionName, name.lexeme);

    if (!check(TokenType::RPAREN))
    {
        parseParameterList(func);
    }

    consume(TokenType::RPAREN, "Expected ')'");
    consumeKeyword("spits", "Expected 'spits'");
    func->returnType = parseDataType();
    func->body = parseBlock();

    return func;
}


// =========================================
// 3. MAIN BLOCK (Task 2)
// =========================================

BlockStmt* Parser::parseMainBlock()
{
    consumeKeyword("maincharacter", "Expected 'maincharacter'");
    return parseBlock();
}


// =========================================
// 4. PROGRAM & TOP-LEVEL DECLARATIONS (Tasks 1 & 5)
// =========================================

Program* Parser::parseProgram()
{
    Token start = consumeKeyword("period", "Expected 'period'");
    Token name = consume(TokenType::IDENTIFIER, "Expected program name");
    consume(TokenType::SEMICOLON, "Expected ';'");

    Program* program = new Program();
    program->location = SourceLocation(start.line, start.column);
    copyName(program->programName, name.lexeme);

    while (!checkKeyword("maincharacter") && !isAtEnd())
    {
        int before = currentIndex;

        if (checkKeyword("sus"))
        {
            program->addGlobalDeclaration(parseVariableDeclaration());
        }
        else if (checkKeyword("lock"))
        {
            program->addGlobalDeclaration(parseConstantDeclaration());
        }
        else if (checkKeyword("sidequests"))
        {
            program->addFunction(parseFunctionDeclaration());
        }
        else
        {
            reportError("Expected 'sus', 'lock', 'sidequests', or 'maincharacter'");
            synchronize();
        }

        if (currentIndex == before && !isAtEnd())
        {
            advance();
        }
    }

    if (!checkKeyword("maincharacter"))
    {
        reportError("Missing 'maincharacter'");
        return program;
    }

    program->mainBlock = parseMainBlock();
    consume(TokenType::END_OF_FILE, "Expected EOF after maincharacter");

    return program;
}
