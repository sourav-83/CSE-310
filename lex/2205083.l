%{

#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include "SymbolTable.hpp"

using namespace std;

// flex -o lex.yy.cpp 2205083.l
// g++ lex.yy.cpp -o scanner
// ./scanner input1.txt

int errorCount = 0;
int lineCount = 1;

ofstream tokenFile;
ofstream logFile;
SymbolTable st(7);

string string_buf = "";
string log_string_buf = "";

string comment_buf = "";

void printKeyword(string token)
{
    tokenFile << "<" << token << "> ";
    logFile << "Line no " << lineCount << ": Token <" << token << "> Lexeme " << yytext << " found\n\n";
}

void printOpPunc(string token, string lexeme)
{
    tokenFile << "<" << token << ", " << lexeme << "> ";
    logFile << "Line no " << lineCount << ": Token <" << token << "> Lexeme " << lexeme << " found\n\n";
}

void printError(string errorType, string lexeme, int line = lineCount)
{
    errorCount++;
    logFile << "Error at line no " << line << ": " << errorType << " " << lexeme << "\n\n";
}

char getEscapeChar(char c)
{
    if (c == 'n') return '\n';
    else if (c == 't') return '\t';
    else if (c == '\\') return '\\';
    else if (c == '\'') return '\'';
    else if (c == '\"') return '\"';
    else if (c == 'a') return '\a';
    else if (c == 'f') return '\f';
    else if (c == 'r') return '\r';
    else if (c == 'b') return '\b';
    else if (c == 'v') return '\v';
    else if (c == '0') return '\0';
    else return c;
}

void insertToSymbolTable(string name, string type)
{
    SymbolInfo* sym = new SymbolInfo(name, type);
    if (st.insert(sym, logFile))
    {
        st.printAll(logFile);
        logFile << "\n";
    }
    else{
        logFile << "\n";
    }
}

%}

%option noyywrap

WHITESPACE        [ \t\f\r\v]+
NEWLINE          \r?\n
DIGIT            [0-9]
LETTER           [a-zA-Z]
ALPHANEUMERAL    [a-zA-Z0-9_]

ID               ({LETTER}|_)({ALPHANEUMERAL})*
CONST_INT        {DIGIT}+
CONST_FLOAT      {DIGIT}+({DIGIT}*\.{DIGIT}+)?([Ee][+-]?{DIGIT}+)?|\.{DIGIT}+([Ee][+-]?{DIGIT}+)?

TOO_MANY_DECIMAL [0-9]*\.[0-9]*\.[0-9\.]*([Ee][+-]?[0-9\.]+)?
ILLFORMED_NUM    [0-9]*(\.[0-9]+)?[Ee][+-]?[0-9]*([0-9\.]+|[a-zA-Z_])+|[0-9]+\.[0-9]+[a-zA-Z_]+
INVALID_SUFFIX   {DIGIT}+{ID}

%x STRING_STATE
%x SINGLE_LINE_COMMENT
%x MULTI_LINE_COMMENT

%%

{WHITESPACE}    {}
{NEWLINE}       { lineCount++; }

"if"            { printKeyword("IF"); }
"else"          { printKeyword("ELSE"); }
"for"           { printKeyword("FOR"); }
"while"         { printKeyword("WHILE"); }
"do"            { printKeyword("DO"); }
"break"         { printKeyword("BREAK"); }
"int"           { printKeyword("INT"); }
"char"          { printKeyword("CHAR"); }
"float"         { printKeyword("FLOAT"); }
"double"        { printKeyword("DOUBLE"); }
"void"          { printKeyword("VOID"); }
"return"        { printKeyword("RETURN"); }
"switch"        { printKeyword("SWITCH"); }
"case"          { printKeyword("CASE"); }
"default"       { printKeyword("DEFAULT"); }
"continue"      { printKeyword("CONTINUE"); }
"goto"          { printKeyword("GOTO"); }
"long"          { printKeyword("LONG"); }
"short"         { printKeyword("SHORT"); }
"static"        { printKeyword("STATIC"); }
"unsigned"      { printKeyword("UNSIGNED"); }

"+"|"-"         { printOpPunc("ADDOP", yytext); }
"*"|"/"|"%"     { printOpPunc("MULOP", yytext); }
"++"|"--"       { printOpPunc("INCOP", yytext); }
"<"|"<="|">"|">="|"=="|"!=" { printOpPunc("RELOP", yytext); }
"="             { printOpPunc("ASSIGNOP", yytext); }
"&&"|"||"       { printOpPunc("LOGICOP", yytext); }
"!"             { printOpPunc("NOT", yytext); }
"("             { printOpPunc("LPAREN", yytext); }
")"             { printOpPunc("RPAREN", yytext); }
"["             { printOpPunc("LTHIRD", yytext); }
"]"             { printOpPunc("RTHIRD", yytext); }
","             { printOpPunc("COMMA", yytext); }
";"             { printOpPunc("SEMICOLON", yytext); }

"{" {
    printOpPunc("LCURL", yytext);
    st.enterScope();
}

"}" {
    printOpPunc("RCURL", yytext);
    st.exitScope(logFile);
}

{CONST_INT} {
    tokenFile << "<CONST_INT, " << yytext << "> ";
    logFile << "Line no " << lineCount << ": Token <CONST_INT> Lexeme " << yytext << " found\n\n";
    insertToSymbolTable(yytext, "CONST_INT");
}

{CONST_FLOAT} {
    tokenFile << "<CONST_FLOAT, " << yytext << "> ";
    logFile << "Line no " << lineCount << ": Token <CONST_FLOAT> Lexeme " << yytext << " found\n\n";
    insertToSymbolTable(yytext, "CONST_FLOAT");
}

\'[^\'\\\r\n]\' {
    char ch = yytext[1];
    tokenFile << "<CONST_CHAR, " << ch << "> ";
    logFile << "Line no " << lineCount << ": Token <CONST_CHAR> Lexeme " << yytext << " found --> <CONST_CHAR, " << ch << ">\n\n";
    insertToSymbolTable(yytext, "CONST_CHAR");
}

\'\\[nt\\\'afrbv0]\' {
    char ch = getEscapeChar(yytext[2]);
    tokenFile << "<CONST_CHAR, " << ch << "> ";
    logFile << "Line no " << lineCount << ": Token <CONST_CHAR> Lexeme " << yytext << " found --> <CONST_CHAR, " << ch << ">\n\n";
    insertToSymbolTable(yytext, "CONST_CHAR");
}

\'\' {
    printError("Empty character constant error", yytext);
}

\'([^\'\\\r\n]|\\.)*\' {
    printError("Multi character constant error", yytext);
}

\'([^\'\\\r\n]|\\.)* {
    printError("Unterminated character", yytext);
}

{ID} {
    tokenFile << "<ID, " << yytext << "> ";
    logFile << "Line no " << lineCount << ": Token <ID> Lexeme " << yytext << " found\n\n";
    insertToSymbolTable(yytext, "ID");
}

{TOO_MANY_DECIMAL} {
    printError("Too many decimal points", yytext);
}

{ILLFORMED_NUM} {
    printError("Ill formed number", yytext);
}

{INVALID_SUFFIX} {
    printError("Invalid prefix on ID or invalid suffix on Number", yytext);
}

\" {
    string_buf = "";
    log_string_buf = "\"";
    BEGIN(STRING_STATE);
}

<STRING_STATE>\" {
    log_string_buf += "\"";
    tokenFile << "<STRING, " << string_buf << "> ";
    logFile << "Line no " << lineCount << ": Token <STRING> Lexeme " << log_string_buf << " found --> <STRING, " << string_buf << ">\n\n";
    BEGIN(INITIAL);
}

<STRING_STATE>\\\r?\n {
    log_string_buf += yytext;
    lineCount++;
}

<STRING_STATE>\\[nt\\\'\"afrbv0] {
    log_string_buf += yytext;
    string_buf += getEscapeChar(yytext[1]);
}

<STRING_STATE>\r?\n {
    printError("Unterminated string", log_string_buf, string_start_line);
    lineCount++;
    BEGIN(INITIAL);
}

<STRING_STATE><<EOF>> {
    printError("Unterminated string", log_string_buf, string_start_line);
    BEGIN(INITIAL);
}

<STRING_STATE>. {
    log_string_buf += yytext[0];
    string_buf += yytext[0];
}

\/\/ {
    comment_buf = "//";
    BEGIN(SINGLE_LINE_COMMENT);
}

<SINGLE_LINE_COMMENT>\\\r?\n {
    comment_buf += yytext;
    lineCount++;
}

<SINGLE_LINE_COMMENT>\r?\n {
    logFile << "Line no " << lineCount << ": Token <COMMENT> Lexeme " << comment_buf << " found\n\n";
    lineCount++;
    BEGIN(INITIAL);
}

<SINGLE_LINE_COMMENT>. {
    comment_buf += yytext[0];
}

\/\* {
    comment_buf = "/*";
    BEGIN(MULTI_LINE_COMMENT);
}

<MULTI_LINE_COMMENT>\*\/ {
    comment_buf += "*/";
    logFile << "Line no " << lineCount << ": Token <COMMENT> Lexeme " << comment_buf << " found\n\n";
    BEGIN(INITIAL);
}

<MULTI_LINE_COMMENT>\r?\n {
    comment_buf += yytext;
    lineCount++;
}

<MULTI_LINE_COMMENT><<EOF>> {
    printError("Unterminated comment", comment_buf, comment_start_line);
    BEGIN(INITIAL);
}

<MULTI_LINE_COMMENT>. {
    comment_buf += yytext[0];
}

. {
    printError("Unrecognized character", yytext);
}

%%

int main(int argc, char** argv) {
    
    if (argc != 2)
    {
        cout<< "Please provide input file name and try again\n";
        return 0;
    }

    FILE *fin = fopen(argv[1], "r");
    if (fin == nullptr)
    {
        cout << "Cannot open speficied file\n";
        return 0;
    }

    string tokenFileName =  "2205083_token.txt";
    string logFileName = "2205083_log.txt";
    tokenFile.open(tokenFileName);
    logFile.open(logFileName);

    yyin = fin;
    yylex();

    st.printAll(logFile);

    logFile << "\nTotal lines: " << lineCount << "\n";
    logFile << "Total errors: " << errorCount << "\n";

    fclose(fin);
    tokenFile.close();
    logFile.close();

    return 0;

}