#include <iostream>
#include <fstream>
#include <vector>
#include "parser/parser.h"
#include "lexer/lexer.h"
#include "errors/error_handler.h"

using namespace std;

const int MAX_TOKENS = 2000;

// Runs syntax analysis on a fixed-size Token array without pointers or vectors
void runSyntaxAnalysis(Token tokenArray[], int tokenCount)
{
    if (tokenArray == 0 || tokenCount <= 0)
    {
        cout << "\nNo tokens available for syntax analysis.\n";
        return;
    }

    Parser parser(tokenArray, tokenCount);

    cout << "\nLexer tokens successfully passed to parser.\n";

    Program* astRoot = parser.parseProgram();

    if (parser.hadError())
    {
        parser.printErrors();
        cout << "\nSyntax analysis completed with errors.\n";
    }
    else
    {
        cout << "\nSyntax analysis completed successfully.\n";
    }

    if (astRoot != 0)
    {
        cout << "\nProgram Name : " << astRoot->programName << "\n";
        cout << "Globals      : " << astRoot->globalCount << "\n";
        cout << "Functions    : " << astRoot->functionCount << "\n";
        cout << "Main Block   : "
             << (astRoot->mainBlock != 0 ? "Present" : "Missing") << "\n";
    }
    delete astRoot;
}

int main()
{
    // 1. Read source code
    // Handled by the lexer workflow.

    // 2. Run lexer
    ErrorHandler errorHandler;
    vector<Token> tokenList = runLexer("input_code.txt", errorHandler);

    // 3. Check lexical errors
    if (tokenList.empty())
    {
        cout << "Lexical analysis could not be completed.\n";
        return 1;
    }

    if (errorHandler.hasErrors())
    {
        cout << "\nCompilation stopped due to lexical errors.\n";
        return 1;
    }

    // // SH30: Adds EOF to mark the end of the token stream.
    ofstream outFile("tokens.txt", ios::app);
    Token eofToken;
    eofToken.type = TokenType::END_OF_FILE;
    eofToken.lexeme = "$";
    // eofToken.line = line;
    // eofToken.column = col;
    eofToken.line = tokenList.empty() ? 1 : tokenList.back().line;
    eofToken.column = tokenList.empty() ? 1 : tokenList.back().column;

    // tokenList.push_back(eofToken);

    // 4. Copy tokens into a fixed-size array for the parser
    int tokenCount = (int)tokenList.size();
    if (tokenCount > MAX_TOKENS)
    {
        tokenCount = MAX_TOKENS;
    }

    Token tokenArray[MAX_TOKENS];
    for (int i = 0; i < tokenCount; i++)
    {
        tokenArray[i] = tokenList[i];
    }

    // =================================
    // CONNECT LEXER WITH PARSER
    // =================================
    runSyntaxAnalysis(tokenArray, tokenCount);

    Parser parser(tokenList.data(), (int)tokenList.size());

    cout << "\nLexer tokens successfully passed to parser.\n";

    outFile << eofToken.line << "\t\t"
            << eofToken.column << "\t\t"
            << tokenTypeToString(eofToken.type) << "\t\t"
            << eofToken.lexeme << "\n";

    cout << "[" << eofToken.line << ":" << eofToken.column << "] "
         << tokenTypeToString(eofToken.type) << " -> "
         << eofToken.lexeme << "\n";

    outFile.close();

    // 5. Run parser
    // To be implemented.

    // 6. Print AST
    // To be implemented.

    // 7. Run semantic analyzer if parsing succeeds
    // To be implemented.

    // 8. Display final compiler status
    cout << "\nLexical analysis completed successfully.\n";

    return 0;
}