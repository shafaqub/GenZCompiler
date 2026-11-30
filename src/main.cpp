#include <iostream>
#include <fstream>
#include <vector>
#include "parser/parser.h"
#include "lexer/lexer.h"
#include "errors/error_handler.h"
#include "Semantic/Semantic.h"

using namespace std;

const int MAX_TOKENS = 2000;

void printIndent(ofstream& out, int level)
{
    for (int i = 0; i < level; i++)
    {
        out << "  ";
    }
}

void saveAstToFile(Program* root, const string& filename)
{
    ofstream out(filename); // creates if missing, overwrites on next run
    if (!out.is_open())
    {
        std::cout << "Warning: Could not open " << filename << " for writing.\n";
        return;
    }

    if (root == nullptr)
    {
        out << "Empty AST\n";
        out.close();
        return;
    }

    out << "Program: " << root->programName << "\n";
    out << "  Globals (" << root->globalCount << ")\n";
    for (int i = 0; i < root->globalCount; i++)
    {
        out << "    Global[" << i << "]\n";
    }

    out << "  Functions (" << root->functionCount << ")\n";
    for (int i = 0; i < root->functionCount; i++)
    {
        out << "    Function[" << i << "]\n";
    }

    if (root->mainBlock != nullptr)
    {
        out << "  MainBlock: Present\n";
    }
    else
    {
        out << "  MainBlock: Missing\n";
    }

    out.close();
}

// Runs syntax analysis on a fixed-size Token array without pointers or vectors
Program* runSyntaxAnalysis(Token tokenArray[], int tokenCount, bool& hasSyntaxError)
{
    hasSyntaxError = false;
    if (tokenArray == nullptr || tokenCount <= 0)
    {
        cout << "\nNo tokens available for syntax analysis.\n";
        hasSyntaxError = true;
        return nullptr;
    }

    Parser parser(tokenArray, tokenCount);

    cout << "\nLexer tokens successfully passed to parser.\n";

    Program* astRoot = parser.parseProgram();

    if (parser.hadError())
    {
        parser.printErrors();
        cout << "\nSyntax analysis completed with errors.\n";
        hasSyntaxError = true;
    }
    else
    {
        cout << "\nSyntax analysis completed successfully.\n";
    }

    if (astRoot != nullptr)
    {
        std::cout << "\nProgram Name : " << astRoot->programName << "\n";
        std::cout << "Globals      : " << astRoot->globalCount << "\n";
        std::cout << "Functions    : " << astRoot->functionCount << "\n";
        std::cout << "Main Block   : "
                  << (astRoot->mainBlock != nullptr ? "Present" : "Missing") << "\n";

        saveAstToFile(astRoot, "ast.txt");
    }
    return astRoot;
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

    // parser
    bool hasSyntaxError = false;
    Program* astRoot = runSyntaxAnalysis(tokenArray, tokenCount, hasSyntaxError);
    delete astRoot;

    // //SH30: Adds EOF to mark the end of the token stream.
    ofstream outFile("tokens.txt", ios::app);
    Token eofToken;
    eofToken.type = TokenType::END_OF_FILE;
    eofToken.lexeme = "$";
    // eofToken.line = line;
    // eofToken.column = col;
    eofToken.line = tokenList.empty() ? 1 : tokenList.back().line;
    eofToken.column = tokenList.empty() ? 1 : tokenList.back().column;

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

    // outFile.close();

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