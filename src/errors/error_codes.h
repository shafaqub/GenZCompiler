#ifndef ERROR_CODES_H
#define ERROR_CODES_H

namespace ErrorCodes
{
    // Lexical error codes.
    static const char* const L001 = "L001";
    static const char* const L002 = "L002";
    static const char* const L003 = "L003";
    static const char* const L004 = "L004";
    static const char* const L005 = "L005";
    static const char* const L006 = "L006";

    // Syntax error codes.
    static const char* const S001 = "S001";
    static const char* const S002 = "S002";
    static const char* const S003 = "S003";
    static const char* const S004 = "S004";
    static const char* const S005 = "S005";
    static const char* const S006 = "S006";
    static const char* const S007 = "S007";
    static const char* const S008 = "S008";

    // Semantic error codes.
    static const char* const M001 = "M001"; // Undeclared identifier
    static const char* const M002 = "M002"; // Duplicate declaration
    static const char* const M003 = "M003"; // Assignment type mismatch
    static const char* const M004 = "M004"; // Invalid operator operand types
    static const char* const M005 = "M005"; // Invalid condition type
    static const char* const M006 = "M006"; // Constant or immutable modification
    static const char* const M007 = "M007"; // Identifier outside accessible scope
    static const char* const M008 = "M008"; // Undeclared function
    static const char* const M009 = "M009"; // Incorrect function argument count
    static const char* const M010 = "M010"; // Function argument type mismatch
    static const char* const M011 = "M011"; // Return type mismatch
    static const char* const M012 = "M012"; // Missing required return
    static const char* const M013 = "M013"; // Invalid use of EMPTY function
    static const char* const M014 = "M014"; // dip or skip outside loops
    static const char* const M015 = "M015"; // Use before initialization
    static const char* const M016 = "M016"; // Invalid grindset range type
    static const char* const M017 = "M017"; // Constant declared without initializer
    static const char* const M018 = "M018"; // Missing mandatory main block
    static const char* const M019 = "M019"; // Invalid input target
}

#endif