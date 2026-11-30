
#include "error_handler.h"
#include "error_codes.h"

#include <iostream>
#include <fstream>

using namespace std;

#define RED "\033[31m"
#define RESET "\033[0m"

// Finds the exact position of an error inside a malformed number.
int getNumberErrorOffset(const string& lexeme)
{
    size_t firstDot = lexeme.find('.');

    if (firstDot != string::npos)
    {
        size_t secondDot = lexeme.find('.', firstDot + 1);

        if (secondDot != string::npos)
        {
            return (int)secondDot;
        }
    }

    for (int i = 0; i < (int)lexeme.length(); i++)
    {
        char ch = lexeme[i];

        if ((ch >= 'a' && ch <= 'z') ||
            (ch >= 'A' && ch <= 'Z') ||
            ch == '_')
        {
            return i;
        }
    }

    if (!lexeme.empty() && lexeme.back() == '.')
    {
        return (int)lexeme.length() - 1;
    }

    if (!lexeme.empty() && lexeme[0] == '.')
    {
        return 0;
    }

    return 0;
}

// Finds the exact position of an invalid character literal.
int getCharErrorOffset(const string& lexeme)
{
    if (lexeme.length() == 2)
    {
        return 1;
    }

    if (lexeme.length() > 3 &&
        lexeme[0] == '\'' &&
        lexeme[lexeme.length() - 1] == '\'')
    {
        return 2;
    }

    if (lexeme.length() >= 2 &&
        lexeme[0] == '\'' &&
        lexeme[lexeme.length() - 1] != '\'')
    {
        return (int)lexeme.length() - 1;
    }

    return 0;
}

// Detects lexical errors L001-L006.
void ErrorHandler::checkToken(const string& tokenType,
                              const string& lexeme,
                              const string& sourceLine,
                              int line,
                              int column)
{
    int caretColumn = column;
    int caretLength = 1;

    if (tokenType == "INVALID_CHARACTER")
    {
        addError(
            ErrorCodes::L001,
            "Invalid Character",
            lexeme,
            "invalid character '" + lexeme + "'",
            sourceLine,
            line,
            column,
            column,
            caretLength
        );
    }
    else if (tokenType == "INVALID_IDENTIFIER")
    {
        // The offending character position is supplied by the lexer.
        addError(
            ErrorCodes::L002,
            "Invalid Identifier",
            lexeme,
            "invalid identifier '" + lexeme + "'",
            sourceLine,
            line,
            column,
            column,
            caretLength
        );
    }
    else if (tokenType == "INVALID_NUMBER")
    {
        int errorOffset = getNumberErrorOffset(lexeme);
        caretColumn = column + errorOffset;

        addError(
            ErrorCodes::L003,
            "Malformed Number",
            lexeme,
            "malformed number '" + lexeme + "'",
            sourceLine,
            line,
            column,
            caretColumn,
            caretLength
        );
    }
    else if (tokenType == "UNCLOSED_STRING")
    {
        addError(
            ErrorCodes::L004,
            "Unclosed String",
            lexeme,
            "unclosed string literal",
            sourceLine,
            line,
            column,
            column,
            caretLength
        );
    }
    else if (tokenType == "INVALID_CHAR_LITERAL")
    {
        int errorOffset = getCharErrorOffset(lexeme);
        caretColumn = column + errorOffset;

        addError(
            ErrorCodes::L005,
            "Invalid Character Literal",
            lexeme,
            "invalid character literal",
            sourceLine,
            line,
            column,
            caretColumn,
            caretLength
        );
    }
    else if (tokenType == "INVALID_OPERATOR")
    {
        addError(
            ErrorCodes::L006,
            "Invalid Operator",
            lexeme,
            "invalid operator '" + lexeme + "'",
            sourceLine,
            line,
            column,
            column,
            (int)lexeme.length()
        );
    }
}

// Stores a lexical error in the common diagnostic collection.
void ErrorHandler::addError(string code, string name, string lexeme,
                            string message, string sourceLine,
                            int line, int column,
                            int caretColumn, int caretLength)
{
    Diagnostic error;

    error.code = code;
    error.name = name;
    error.category = "lexical";
    error.lexeme = lexeme;
    error.message = message;
    error.sourceLine = sourceLine;
    error.foundToken = lexeme;

    error.line = line;
    error.column = column;
    error.caretColumn = caretColumn;
    error.caretLength = caretLength;

    errors.push_back(error);
}

// Stores syntax or semantic diagnostics in the same collection.
void ErrorHandler::addDiagnostic(const string& code,
                                 const string& category,
                                 const string& message,
                                 int line,
                                 int column,
                                 const string& foundToken)
{
    Diagnostic error;

    error.code = code;
    error.category = category;
    error.message = message;
    error.foundToken = foundToken;
    error.lexeme = foundToken;

    error.line = line;
    error.column = column;
    error.caretColumn = column;
    error.caretLength = 1;

    errors.push_back(error);
}

// Prints source text and its caret when available.
void printSourceLocation(const Diagnostic& error, ostream& output)
{
    if (error.sourceLine.empty())
    {
        return;
    }

    output << error.sourceLine << "\n";

    for (int i = 1; i < error.caretColumn; i++)
    {
        output << " ";
    }

    int length = error.caretLength;

    if (length < 1)
    {
        length = 1;
    }

    for (int i = 0; i < length; i++)
    {
        output << "^";
    }

    output << "\n";
}

// Displays all diagnostics.
void ErrorHandler::printErrors()
{
    if (errors.empty())
    {
        cout << "No compiler errors found.\n";
        return;
    }

    cout << "\n========== COMPILER ERRORS ==========\n";

    for (const Diagnostic& error : errors)
    {
        cout << RED;

        cout << "[" << error.code << "] "
             << error.category << " error: "
             << "Line " << error.line
             << ", Column " << error.column
             << ": " << error.message << "\n";

        if (error.category == "lexical")
        {
            printSourceLocation(error, cout);
        }
        else if (!error.foundToken.empty())
        {
            cout << "Found: " << error.foundToken << "\n";
        }

        cout << RESET;
    }

    cout << "\nTotal compiler errors: " << errors.size() << "\n";
    cout << "=====================================\n";
}

// Saves all diagnostics to a file.
void ErrorHandler::saveErrors(const string& filename)
{
    ofstream fout(filename);

    if (!fout.is_open())
    {
        cerr << "Could not create error report file.\n";
        return;
    }

    if (errors.empty())
    {
        fout << "No compiler errors found.\n";
        return;
    }

    for (const Diagnostic& error : errors)
    {
        fout << "[" << error.code << "] "
             << error.category << " error: "
             << "Line " << error.line
             << ", Column " << error.column
             << ": " << error.message << "\n";

        if (error.category == "lexical")
        {
            printSourceLocation(error, fout);
        }
        else if (!error.foundToken.empty())
        {
            fout << "Found: " << error.foundToken << "\n";
        }

        fout << "\n";
    }

    fout.close();
}

// Checks whether any compiler errors exist.
bool ErrorHandler::hasErrors()
{
    return !errors.empty();
}

// Checks whether errors exist in a specific category.
bool ErrorHandler::hasErrors(const string& category)
{
    for (const Diagnostic& error : errors)
    {
        if (error.category == category)
        {
            return true;
        }
    }

    return false;
}

// Returns the total number of compiler errors.
int ErrorHandler::getErrorCount()
{
    return (int)errors.size();
}

// Returns the number of errors in a specific category.
int ErrorHandler::getErrorCount(const string& category)
{
    int count = 0;

    for (const Diagnostic& error : errors)
    {
        if (error.category == category)
        {
            count++;
        }
    }

    return count;
}
