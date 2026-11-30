%{

#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <cstring>

using namespace std;

// flex -o lex.yy.cpp 2205083.l
// g++ lex.yy.cpp -o scanner
// ./scanner input.txt

int error = 0;

#define MAX_STACK 1000

char *stack[MAX_STACK];
int top = -1;

void push(const char *tag) {
    if (top >= MAX_STACK - 1) {
        fprintf(stderr, "Stack overflow\n");
        exit(1);
    }
    stack[++top] = strdup(tag);
}

char* pop() {
    if (top < 0) return NULL;
    return stack[top--];
}


void printError(string errorType, string tag)
{
    cout << "Invalid XML: " << errorType << " " << tag << "\n";
}





%}

%option noyywrap

%x IGNORE_STATE


ALPHANEUMERAL    [a-zA-Z0-9_]

TAG <{ALPHANEUMERAL}+>

CLOSED <\/{ALPHANEUMERAL}+>

%%

"<book>" {

    push("<book>");

}

"<title>" {

    push("<title>");

}

"<author>" {

    push("<author>");

}

"</book>" {

    auto str = pop();
    if (str == NULL || strcmp("<book>", str) != 0)
    {
        printError("tag mismatch", "<\book>");
        error = 1;
        BEGIN(IGNORE_STATE);
    }

}

"</title>" {

    auto str = pop();
    if (str == NULL || strcmp("<title>", str) != 0)
    {
        printError("tag mismatch", "<\title>");
        error = 1;
        BEGIN(IGNORE_STATE);
    }

}

"</author>" {

    auto str = pop();
    if (str == NULL || strcmp("<author>", str) != 0)
    {
        printError("tag mismatch", "</author>");
        error = 1;
        BEGIN(IGNORE_STATE);
    }

}

{TAG} {
    
    error = 1;
    printError("tag mismatch", yytext);
    BEGIN(IGNORE_STATE);
}

{CLOSED} {
    
    error = 1;
    printError("tag mismatch", yytext);
    BEGIN(IGNORE_STATE);
}



<INITIAL><<EOF>> {

    auto str = pop();
    if (str == NULL)
    {

    }
    else
    {
     error = 1;
     printError("missing closing tag for", str);

    }

    yyterminate();

}

.|\n {}


<IGNORE_STATE>.|\n {}


<IGNORE_STATE><<EOF>> { yyterminate();}










%%

int main(int argc, char** argv)
{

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

   

    yyin = fin;
    yylex();

    

    fclose(fin);

    if (error == 0) cout<< "Valid XML structure\n";
    
    return 0;

}