
#ifndef DIAGNOSTICS_H
#define DIAGNOSTICS_H

#include <string>

using namespace std;

// Common information stored for every compiler diagnostic.
struct Diagnostic
{
    string code;
    string name;
    string category;
    string lexeme;
    string message;
    string sourceLine;
    string foundToken;

    int line;
    int column;
    int caretColumn;
    int caretLength;

    Diagnostic()
    {
        line = 0;
        column = 0;
        caretColumn = 0;
        caretLength = 1;
    }
};

#endif
