
#ifndef ERROR_HANDLER_H
#define ERROR_HANDLER_H

#include <string>
#include <vector>
#include "diagnostics.h"

using namespace std;

class ErrorHandler
{
private:
    // One collection for lexical, syntax and semantic diagnostics.
    vector<Diagnostic> errors;

public:
    // Lexical error detection.
    void checkToken(const string& tokenType,
                    const string& lexeme,
                    const string& sourceLine,
                    int line,
                    int column);

    // Existing lexical error interface.
    void addError(string code, string name, string lexeme,
                  string message, string sourceLine,
                  int line, int column,
                  int caretColumn, int caretLength);

    // Common interface for syntax and semantic errors.
    void addDiagnostic(const string& code,
                       const string& category,
                       const string& message,
                       int line,
                       int column,
                       const string& foundToken = "");

    // Reporting and storage utilities.
    void printErrors();
    void saveErrors(const string& filename);

    bool hasErrors();
    bool hasErrors(const string& category);

    int getErrorCount();
    int getErrorCount(const string& category);
};

#endif
