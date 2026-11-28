#include <iostream>
#include <vector>

#include "parser/parser.h"
#include "lexer/lexer.h"
#include "errors/error_handler.h"

using namespace std;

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

    // SH30: Adds EOF to mark the end of the token stream.
    Token eofToken;
    eofToken.type = TokenType::END_OF_FILE;
    eofToken.lexeme = "$";
    eofToken.line = line;
    eofToken.column = col;

    tokenList.push_back(eofToken);

    // =================================
    // CONNECT LEXER WITH PARSER
    // =================================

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