
#include <iostream>
#include <fstream>
#include <vector>

#include "parser/parser.h"
#include "lexer/lexer.h"
#include "errors/error_handler.h"
#include "Semantic/Semantic.h"

using namespace std;

const int MAX_TOKENS = 2000;

// Runs syntax analysis using the shared ErrorHandler.
Program* runSyntaxAnalysis(
    Token tokenArray[],
    int tokenCount,
    ErrorHandler& errorHandler)
{
    if (tokenArray == nullptr || tokenCount <= 0)
    {
        cout << "\nNo tokens available for syntax analysis.\n";
        return nullptr;
    }

    // Pass the shared ErrorHandler to the parser.
    Parser parser(tokenArray, tokenCount, errorHandler);

    cout << "\nLexer tokens successfully passed to parser.\n";

    // Generate the Abstract Syntax Tree.
    Program* astRoot = parser.parseProgram();

    // Display syntax analysis results.
    if (parser.hadError())
    {
        cout << "\nSyntax analysis completed with errors.\n";

        // Do not pass an invalid AST to semantic analysis.
        delete astRoot;
        return nullptr;
    }
    else
    {
        cout << "\nSyntax analysis completed successfully.\n";
    }

    // Display AST information.
    if (astRoot != nullptr)
    {
        cout << "\n========== AST SUMMARY ==========\n";

        cout << "Program Name : " << astRoot->programName << "\n";
        cout << "Globals      : " << astRoot->globalCount << "\n";
        cout << "Functions    : " << astRoot->functionCount << "\n";

        cout << "Main Block   : "
             << (astRoot->mainBlock != nullptr ? "Present" : "Missing")
             << "\n";

        cout << "=================================\n";
    }

    return astRoot;

}

int main()
{
    cout << "=================================\n";
    cout << "       AERIS COMPILER\n";
    cout << "=================================\n";

    // Clear the previous semantic symbol table.
    ofstream symbolTableFile("src/output/symboltable.txt");
    symbolTableFile.close();

    // 1. Create one shared ErrorHandler.
    ErrorHandler errorHandler;

    // 2. Perform lexical analysis.
    cout << "\nStarting lexical analysis...\n";

    vector<Token> tokenList = runLexer("input_code.txt", errorHandler);

    // 3. Check whether lexical analysis produced tokens.
    if (tokenList.empty())
    {
        cout << "\nLexical analysis could not be completed.\n";
        return 1;
    }

    // 4. Stop compilation if lexical errors exist.
    if (errorHandler.hasErrors())
    {
        cout << "\nCompilation stopped due to lexical errors.\n";

        errorHandler.printErrors();

        return 1;
    }

    cout << "\nLexical analysis completed successfully.\n";
    cout << "Total tokens generated: " << tokenList.size() << "\n";

    // 5. Check token limit.
    int tokenCount = static_cast<int>(tokenList.size());

    if (tokenCount > MAX_TOKENS)
    {
        cout << "\nToken limit exceeded.\n";
        cout << "Maximum allowed tokens: " << MAX_TOKENS << "\n";

        return 1;
    }

    // 6. Copy tokens into a fixed-size array.
    vector<Token> tokenArray(MAX_TOKENS);

    for (int i = 0; i < tokenCount; i++)
    {
        tokenArray[i] = tokenList[i];
    }

    // 7. Prepare EOF token for token output.
    // Parser manages its own fallback EOF token.
    Token eofToken;

    eofToken.type = TokenType::END_OF_FILE;
    eofToken.lexeme = "$";
    eofToken.line = tokenList.back().line;
    eofToken.column = tokenList.back().column;

    // 8. Save EOF information to tokens.txt.
    ofstream outFile("src/output/tokens.txt", ios::app);

    if (outFile.is_open())
    {
        outFile << eofToken.line << "\t\t"
                << eofToken.column << "\t\t"
                << tokenTypeToString(eofToken.type) << "\t\t"
                << eofToken.lexeme << "\n";

        outFile.close();
    }
    else
    {
        cout << "\nWarning: Could not open src/output/tokens.txt.\n";
    }

    cout << "\nEOF Token: ["
         << eofToken.line << ":"
         << eofToken.column << "] "
         << tokenTypeToString(eofToken.type)
         << " -> " << eofToken.lexeme << "\n";

    // 9. Perform syntax analysis exactly once.
    cout << "\nStarting syntax analysis...\n";

    Program* astRoot = runSyntaxAnalysis(
        tokenArray.data(),
        tokenCount,
        errorHandler
    );


    // 10. Perform semantic analysis only if syntax analysis succeeds.
    if (astRoot != nullptr)
    {
        cout << "\nStarting semantic analysis...\n";

        SemanticAnalyzer* semanticAnalyzer = new SemanticAnalyzer(errorHandler);

        semanticAnalyzer->analyzeProgram(astRoot);

        delete semanticAnalyzer;
        delete astRoot;
    }
    else
    {
        cout << "\nCompilation stopped due to syntax errors.\n";
        errorHandler.printErrors();
        return 1;
    }

    // Save all compiler diagnostics.
errorHandler.saveErrors("src/output/compiler_errors.txt");

    // 10. Display final compiler status.
    cout << "\n=================================\n";
    cout << "       COMPILER FINISHED\n";
    cout << "=================================\n";

    if (errorHandler.hasErrors())
    {
        cout << "Result: Compilation completed with errors.\n";
        return 1;
    }

    cout << "\033[32mCompilation Successful!\033[0m\n";
    cout << "Lexical, syntax, and semantic analysis completed successfully.\n";
    return 0;
}
